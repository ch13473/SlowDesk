#include "sound.hpp"
#include "mixer.hpp"
#include "storage/atomic.hpp"
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <commdlg.h>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <vector>

namespace sound {
namespace fs=std::filesystem;
using Microsoft::WRL::ComPtr;
namespace {
using std::wstring;
using std::to_wstring;
using std::lock_guard;
constexpr int modeMask=3;
constexpr const wchar_t* places[]={L"随天气和活动",L"雨夜书房",L"午后咖啡",L"清晨森林",L"海边放空",L"冬日壁炉",L"深夜自习",L"田园午睡"};
constexpr const wchar_t* titles[]={L"窗沿 · 钢琴",L"午后慢拍 · 轻爵士",L"树梢 · 拨弦",L"潮汐 · 氛围",
                                    L"细雨 · 钢琴",L"留白 · Lo-Fi",L"风向南 · 拨弦",L"月落 · 氛围"};
constexpr const wchar_t* levels[]={L"总音量",L"音乐",L"环境总量",L"雨滴",L"微风",L"水流",L"鸟虫",L"呼噜",
                                    L"互动",L"结束钟声",L"白噪声",L"粉红噪声",L"棕色噪声",L"木火",L"杯碟"};
constexpr const wchar_t* orders[]={L"场景随机",L"分类随机",L"单曲循环",L"列表循环",L"收藏随机",L"导入列表循环"};
constexpr const wchar_t* modes[]={L"静音",L"环境与噪声",L"纯音乐",L"环境与音乐"};
int contextual(int zone,int light,bool rain,int activity,int drink){
    if(drink==2)return 2;
    if(zone==3)return 5;
    if(rain)return 1;
    if(activity==4)return 3;
    if(activity==5||light==2||activity==1||activity==2)return 6;
    if(zone==2||light==0&&zone==4)return 3;
    return 7;
}
int preferred(int preset,int activity){
    if(activity==4||activity==5)return 3;
    if(activity==1||activity==2)return 5;
    constexpr int index[]={0,0,1,2,3,4,5,6};
    return index[preset];
}
void item(HMENU h,int id,const wstring& label,bool checked=false){
    AppendMenuW(h,MF_STRING|(checked?MF_CHECKED:0)|(id?0:MF_GRAYED),id,label.c_str());
}
void line(HMENU h){AppendMenuW(h,MF_SEPARATOR,0,nullptr);}
HMENU sub(HMENU h,const wstring& label){
    auto m=CreatePopupMenu();
    if(!m||!AppendMenuW(h,MF_POPUP,reinterpret_cast<UINT_PTR>(m),label.c_str())){
        if(m)DestroyMenu(m);
        throw E_FAIL;
    }
    return m;
}
void check(HRESULT hr){if(FAILED(hr))throw hr;}
struct COM {
    COM(){check(CoInitializeEx(nullptr,COINIT_MULTITHREADED));}
    ~COM(){CoUninitialize();}
};
// Endpoint changes invalidate playback. A new output is opened only on an explicit
// Play command. No writes to endpoint/session volume or speaker settings.
struct Watcher final:IMMNotificationClient {
    std::atomic<ULONG> refs{1};
    std::atomic<bool> changed{};
    wstring endpoint;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p)override{
        if(!p)return E_POINTER;
        *p=nullptr;
        if(id!=__uuidof(IUnknown)&&id!=__uuidof(IMMNotificationClient))return E_NOINTERFACE;
        *p=static_cast<IMMNotificationClient*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f,ERole r,LPCWSTR)override{
        if(f==eRender&&r==eMultimedia)changed=true;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR id)override{if(id&&endpoint==id)changed=true;return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR id,DWORD flags)override{if(id&&endpoint==id&&flags!=DEVICE_STATE_ACTIVE)changed=true;return S_OK;}
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY)override{return S_OK;}
};
struct Output {
    ComPtr<IMMDeviceEnumerator> enumerator;
    ComPtr<Watcher> watcher;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render;
    UINT32 capacity{};
    bool listening{},started{};
    ~Output(){
        if(started)client->Stop();
        if(listening)enumerator->UnregisterEndpointNotificationCallback(watcher.Get());
    }
    void open(wstring& bound){
        check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&enumerator)));
        watcher.Attach(new Watcher);

        ComPtr<IMMDevice> dev;
        check(enumerator->GetDefaultAudioEndpoint(eRender,eMultimedia,&dev));
        LPWSTR p=nullptr;check(dev->GetId(&p));
        bool match=bound.empty()||bound==p;
        if(bound.empty())bound=p;
        CoTaskMemFree(p);if(!match)throw E_ABORT;
        watcher->endpoint=bound;
        check(enumerator->RegisterEndpointNotificationCallback(watcher.Get()));listening=true;
        ComPtr<IMMDevice> verify;
        check(enumerator->GetDefaultAudioEndpoint(eRender,eMultimedia,&verify));
        check(verify->GetId(&p));match=bound==p;CoTaskMemFree(p);if(!match)throw E_ABORT;
        check(dev->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,&client));
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
        check(client->Initialize(AUDCLNT_SHAREMODE_SHARED,
             AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY|AUDCLNT_STREAMFLAGS_NOPERSIST,
             1200000,0,&fmt,nullptr));
        check(client->GetBufferSize(&capacity));
        check(client->GetService(IID_PPV_ARGS(&render)));
    }
    int available(){
        if(watcher->changed)throw E_ABORT;
        UINT32 used{};check(client->GetCurrentPadding(&used));
        return int(capacity-used);
    }
    void write(const short* samples,int n){
        if(watcher->changed)throw E_ABORT;
        BYTE* p{};check(render->GetBuffer(n,&p));memcpy(p,samples,n*4);
        check(render->ReleaseBuffer(n,0));
        if(!started){check(client->Start());started=true;}
    }
};
struct Levels {
    std::array<int,lanes> gain=Mix{}.volume;
    int preset{},mode=3;
    bool valid()const{
        return mode>0&&mode<=modeMask&&preset>=0&&preset<=7&&
            std::all_of(gain.begin(),gain.end(),[](int i){return i>=0&&i<=100;});
    }
};
struct Settings:Levels {
    Levels custom;
    bool saved{},locked{};
    int order{},style{},favorites{},avoid{},selected{};
    std::string encode()const{
        std::ostringstream os;
        os<<"SlowDeskSound 1 "<<saved<<" "<<locked<<" "<<order<<" "<<style<<" "<<favorites<<" "<<avoid<<" "<<selected;
        for(auto set:{static_cast<const Levels*>(this),&custom}){
            os<<" "<<set->preset<<" "<<set->mode;
            for(auto v:set->gain)os<<" "<<v;
        }
        return os.str();
    }
    bool decode(const std::string& text){
        std::istringstream in(text);
        Settings s;std::string tag;int v=0;
        in>>tag>>v>>s.saved>>s.locked>>s.order>>s.style>>s.favorites>>s.avoid>>s.selected;
        for(auto set:{static_cast<Levels*>(&s),&s.custom}){
            in>>set->preset>>set->mode;for(auto& val:set->gain)in>>val;
        }
        if(in&&tag=="SlowDeskSound"&&v==1&&s.valid()&&s.custom.valid()&&s.order>=0&&s.order<5&&s.style>=0&&s.style<4&&
           s.selected>=0&&s.selected<originals&&s.favorites>=0&&s.favorites<256&&s.avoid>=0&&s.avoid<256&&s.encode()==text){*this=s;return true;}
        return false;
    }
};
}
struct Engine::State {
    fs::path root;
    OutputMode outputMode{};
    Settings cfg;
    localfile::Bytes original;
    std::atomic<int> result{0};
    std::mutex guard;
    std::jthread worker;
    wstring bound;
    std::array<fs::path,maxTracks-originals> paths;
    int count=originals;
    int song{},scene=7,context=7,activity{},generation{},signal{};
    std::array<int,5> history{-1,-1,-1,-1,-1};
    Noise selection{uint32_t(GetTickCount64())|1u};
    bool enabled{},suppressed{},saveError{},fileError{};
    ULONGLONG deadline{};
    explicit State(fs::path dir,OutputMode mode):root(std::move(dir)),outputMode(mode){
        try{
            fs::create_directories(root);
            if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
            original=localfile::read(root/"sound.dat");if(original&&!cfg.decode(*original))saveError=true;
        }catch(...){saveError=true;}
        scene=cfg.preset?cfg.preset:context;
        song=cfg.locked||cfg.order?cfg.selected:preferred(scene,activity);
        history[0]=song;
    }
    ~State(){stop();}
    void save(){
        if(saveError)return;
        auto temp=cfg;
        temp.favorites&=255;temp.avoid&=255;
        if(song<originals)temp.selected=song;
        else temp.locked=false;
        if(temp.order==5)temp.order=0;
        try{
            if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
            if(localfile::read(root/"sound.dat")!=original)throw E_ACCESSDENIED;
            auto bytes=temp.encode();
            saveError=!localfile::replace(root/"sound.dat",bytes);
            if(!saveError)original=std::move(bytes);
        }catch(...){saveError=true;}
    }
    wstring title(int n) const {
        if(n<originals)return titles[n];
        auto stem=paths[n-originals].stem().wstring();
        std::replace(stem.begin(),stem.end(),L'&',L'_');
        return stem.substr(0,34);
    }
    void choose(int id){
        if(id!=song){
            for(int i=4;i>0;i--)history[i]=history[i-1];
            history[0]=song=id;
        }
        ++generation;
    }
    void next(bool force=false){
        if(!force&&(cfg.locked||cfg.order==2)){choose(song);return;}
        int best=-1;float score=-1e5f;
        for(int i=0;i<count;i++){
            if((cfg.avoid>>i)&1)continue;
            if(cfg.order==5&&i<originals)continue;
            if(cfg.order==4&&!(cfg.favorites>>i&1))continue;
            if(cfg.order==1&&(i>=originals||i%4!=cfg.style))continue;
            if(!cfg.order&&i>=originals)continue;
            float fit=selection.next();
            if(cfg.order==3||cfg.order==5)fit=-float((i+count-song-1)%count);
            else {
                if(cfg.order==0){
                    auto target=preferred(scene,activity);
                    if(i==target)fit+=4;
                    else if(i%4==target%4)fit+=2;
                    if((activity==4||activity==5)&&i%4==1)fit-=5;
                }
                for(int j=0;j<5;j++)if(i==history[j])fit-=j==0?60.f:2.f/j;
            }
            if(fit>score){score=fit;best=i;}
        }
        if(best>=0)choose(best);
        else if(force){
            for(int i=0;i<originals;i++)if(!(cfg.avoid>>i&1)){choose(i);return;}
            enabled=false;
        }
    }
    void syncScene(){
        int desired=cfg.preset?cfg.preset:context;
        if(desired==scene)return;
        scene=desired;
        if(!cfg.locked&&!cfg.order)next(true);
    }
    Mix mix()const{
        Mix m;
        m.preset=scene;m.track=song;m.volume=cfg.gain;
        if(!(cfg.mode&1)){
            for(int k=Nature;k<lanes;k++)if(k!=Bell)m.volume[k]=0;
        }
        if(!(cfg.mode&2))m.volume[Music]=0;
        return m;
    }
    // Mixer and WASAPI live only for the playback session. Silence/lock joins
    // the worker; endpoint errors latch until the user explicitly re-arms it.
    void loop(std::stop_token token)noexcept{
        try{
            COM com;
            Output output;
            bool probe=outputMode==OutputMode::Offline;
            if(!probe)output.open(bound);
            result=1;
            Mixer m;
            m.random.state=uint32_t(GetTickCount64())|1u;
            short pcm[2*chunk]{};
            int active=-2,revision=-1;
            float level=0;
            int64_t length=0,elapsed=0;
            auto due=GetTickCount64();
            while(!token.stop_requested()){
                if(!probe&&output.available()<chunk){Sleep(12);continue;}
                Mix request;
                int sequence,trigger;
                fs::path imported;
                {
                    lock_guard lock(guard);
                    request=mix();sequence=generation;
                    trigger=signal;signal=0;
                    if(song>=originals&&revision!=sequence)imported=paths[song-originals];
                }
                if(!request.volume[Music])request.track=-1;
                bool change=active!=request.track||revision!=sequence;
                if(change&&level>0)level=std::max(0.f,level-.068f);
                if(change&&level==0){
                    active=request.track;revision=sequence;elapsed=0;
                    if(m.wave.file.is_open())m.wave.file.close();
                    if(active>=originals){
                        if(imported.empty()){lock_guard lock(guard);imported=paths[active-originals];}
                        if(!m.wave.open(imported)){
                            lock_guard lock(guard);
                            fileError=true;cfg.gain[Music]=0;active=-1;
                        }else length=int64_t(m.wave.frames)*rate/m.wave.hz;
                    }else length=rate*(97+m.random.bits()%38);
                    m.lastTrack=-2;
                }
                if(!change&&active>=0){
                    float tail=std::clamp((length-elapsed)/(1.3f*rate),0.f,1.f);
                    level=std::min(tail,level+.029f);
                }
                request.track=active;
                for(int i=1;i<=12;++i)if(trigger&(1<<i))m.signal(i);
                m.render(pcm,chunk,request,level);
                if(!probe){
                    if(outputMode==OutputMode::SilentEndpoint)std::fill_n(pcm,chunk*2,short(0));
                    output.write(pcm,chunk);
                }
                else {
                    due+=chunk*1000/rate;
                    auto t=GetTickCount64();
                    if(t<due)Sleep(DWORD(due-t));else due=t;
                }
                elapsed+=chunk;
                if(active>=0&&elapsed>=length&&!change){
                    lock_guard lock(guard);
                    if(revision==generation)next();
                }
            }
        }catch(...){result=3;}
    }
    void stop(){
        if(worker.joinable()){worker.request_stop();worker.join();}
        signal=0;
    }
    void run(bool explicitPlay=false){
        bool on;
        {
            lock_guard lock(guard);
            if(deadline&&GetTickCount64()>=deadline){enabled=false;deadline=0;}
            on=enabled&&cfg.gain[Master]>0;
        }
        if(!on||suppressed){
            stop();if(result!=3||!on)result=on?2:0;
            return;
        }
        if(result==3&&!explicitPlay)return;
        if(result==3)stop();
        if(!worker.joinable()){
            if(explicitPlay)bound.clear();
            result=4;
            try{worker=std::jthread([this](std::stop_token token){loop(token);});}
            catch(...){result=3;}
        }
    }
    void show(HMENU parent){
        lock_guard lock(guard);
        HMENU main=sub(parent,L"声音  ·  "+wstring(result==3?L"输出已断开":result==2?L"已暂停":modes[result?cfg.mode:0]));
        item(main,4000,result==3?L"确认当前设备并播放":result?L"立即静音":L"开启声音");
        if(result==3)item(main,4004,L"保持静音");
        if(fileError)item(main,0,L"文件不可用 · 请检查 16 位 PCM WAV");
        if(saveError)item(main,0,L"声音偏好未保存");
        for(int i=1;i<=3;i++)item(main,4000+i,modes[i],result&&cfg.mode==i);
        line(main);
        HMENU preset=sub(main,L"环境  ·  "+wstring(places[scene]));
        for(int i=0;i<8;i++)item(preset,4010+i,places[i],cfg.preset==i);
        item(preset,4020,L"记住此组合");
        item(preset,cfg.saved?4021:0,L"恢复我的组合");
        HMENU tracks=sub(main,L"音乐  ·  "+title(song));
        item(tracks,4030,L"下一首");
        item(tracks,4031,L"锁定这首歌",cfg.locked);
        item(tracks,4032,L"喜欢，加入收藏",cfg.favorites>>song&1);
        item(tracks,4033,L"不喜欢，跳过");
        item(tracks,4034,L"取消全部跳过标记");
        auto orderMenu=sub(tracks,L"播放顺序  ·  "+wstring(orders[cfg.order]));
        for(int i=0;i<6;i++)if(i!=1)item(orderMenu,
              (i==4&&!cfg.favorites)||(i==5&&count==originals)?0:4040+i,orders[i],cfg.order==i);
        int k=0;
        for(auto name:{L"钢琴随机",L"Lo-Fi 与轻爵士随机",L"拨弦随机",L"氛围随机"}){
            item(orderMenu,4050+k,name,cfg.order==1&&cfg.style==k);k++;
        }
        auto byName=sub(tracks,L"选曲");
        auto likes=sub(tracks,L"收藏夹");
        for(int i=0;i<count;i++){
            item(byName,4060+i,title(i)+(cfg.avoid>>i&1?L"  ·  跳过":L""),i==song);
            if(cfg.favorites>>i&1)item(likes,4060+i,title(i),i==song);
        }
        if(!cfg.favorites)item(likes,0,L"还未收藏");
        auto recent=sub(tracks,L"最近选择");
        for(int i:history)if(i>=0)item(recent,4060+i,title(i),i==song);
        item(tracks,count<maxTracks?4080:0,L"添加本地 WAV  ·  本次列表 "+to_wstring(count-originals)+L"/8");
        auto mixMenu=sub(main,L"分轨音量  ·  "+to_wstring(cfg.gain[Master])+L"%");
        for(int i=0;i<lanes;i++){
            if(i==White||i==Fire)line(mixMenu);
            auto part=sub(mixMenu,wstring(levels[i])+L"   "+to_wstring(cfg.gain[i])+L"%");
            int n=0;
            for(int v:{0,15,25,35,45,55,60,65,75,90,100})
                item(part,4100+16*i+n++,to_wstring(v)+L"%",cfg.gain[i]==v);
        }
        auto timer=sub(main,L"定时静音"+(deadline?L"  ·  还剩 "+to_wstring((deadline-std::min(deadline,GetTickCount64())+59999)/60000)+L" 分钟":wstring{}));
        item(timer,4081,L"不开启",!deadline);
        for(int n:{15,30,60,90,120})item(timer,4400+n,to_wstring(n)+L" 分钟");
        item(main,0,L"选择环境不会自动开启声音");
    }
    bool importWave(const fs::path& selected){
        Wave validation;
        if((selected.has_root_name()&&selected.root_name().wstring().starts_with(L"\\\\"))
            ||!localfile::regular(GetFileAttributesW(selected.c_str()))||!validation.open(selected)){
            lock_guard lock(guard);fileError=true;return false;
        }
        lock_guard lock(guard);
        if(count>=maxTracks)return false;
        paths.at(count-originals)=selected;
        choose(count++);cfg.order=5;cfg.locked=false;fileError=false;
        return true;
    }
    void handle(int id,HWND owner){

        if(id==4080){
            wchar_t file[4096]{};
            OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=owner;
            ofn.lpstrFilter=L"PCM WAV (16 bit)\0*.wav\0\0";ofn.lpstrFile=file;ofn.nMaxFile=4096;
            ofn.Flags=OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
            if(!GetOpenFileNameW(&ofn))return;
            importWave(file);return;
        }
        bool arm=false;
        {
            lock_guard lock(guard);
            if(id==4000){enabled=!enabled||result==3;arm=enabled;}
            else if(id>=4001&&id<=4003){cfg.mode=id-4000;enabled=arm=true;}
            else if(id==4004)enabled=false;
            else if(id==4005)cfg.preset=cfg.preset?0:scene;
            else if(id>=4010&&id<=4017)cfg.preset=id-4010;
            else if(id==4020){cfg.custom=cfg;cfg.saved=true;}
            else if(id==4021&&cfg.saved)static_cast<Levels&>(cfg)=cfg.custom;
            else if(id==4030)next(true);
            else if(id==4031)cfg.locked=!cfg.locked;
            else if(id==4032){
                cfg.favorites^=1<<song;cfg.avoid&=~(1<<song);
                if(!cfg.favorites&&cfg.order==4)cfg.order=0;
            }else if(id==4033){
                cfg.avoid|=1<<song;cfg.favorites&=~(1<<song);cfg.locked=false;
                if(!cfg.favorites&&cfg.order==4)cfg.order=0;
                next(true);
            }else if(id==4034)cfg.avoid=0;
            else if(id>=4040&&id<4046){cfg.order=id-4040;cfg.locked=false;next(true);}
            else if(id>=4050&&id<4054){cfg.order=1;cfg.style=id-4050;cfg.locked=false;next(true);}
            else if(id>=4060&&id<4060+count){choose(id-4060);cfg.avoid&=~(1<<song);fileError=false;}
            else if(id==4081)deadline=0;
            else if(id>=4100&&id<4100+lanes*16){
                constexpr int steps[]={0,15,25,35,45,55,60,65,75,90,100};
                auto k=(id-4100)%16;
                if(k<int(std::size(steps)))cfg.gain[(id-4100)/16]=steps[k];
            }else if(id>4400&&id<=4520)deadline=GetTickCount64()+(id-4400)*60000ULL;
            else return;
            if(!enabled)deadline=0;
            syncScene();
            save();
        }
        run(arm);
    }
};
Engine::Engine(const fs::path& data,OutputMode output):impl(std::make_unique<State>(data,output)){}
Engine::~Engine()=default;
bool Engine::importWave(const fs::path& path){return impl->importWave(path);}
void Engine::menu(HMENU root){impl->show(root);}
void Engine::command(int id,HWND owner){impl->handle(id,owner);}
void Engine::update(int zone,int light,bool rain,int activity,bool suppressed,int drink){
    auto& s=*impl;
    {
        lock_guard lock(s.guard);
        s.suppressed=suppressed;s.context=contextual(zone,light,rain,activity,drink);
        bool changed=activity!=s.activity;
        auto prior=s.scene;
        s.activity=activity;s.syncScene();
        if(changed&&!s.cfg.preset&&!s.cfg.order&&!s.cfg.locked&&prior==s.scene&&s.song!=preferred(s.scene,activity))s.next(true);
    }
    s.run();
}
void Engine::cue(int type){
    lock_guard lock(impl->guard);if(type>=1&&type<=12&&(impl->result==1||impl->result==4))impl->signal|=1<<type;
}
int Engine::status()const{return impl->result;}
}
