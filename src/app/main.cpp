#include "app.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <wtsapi32.h>
#include <chrono>
#include <initguid.h>
#include <powersetting.h>
namespace fs=std::filesystem;
double now(){
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
void App::activities(){
    using focus::Mode;
    const bool available=!(p.full||p.locked||p.asleep||p.displayOff||p.manual||p.focus);
    auto event=study.update(available);
    const auto& s=study.state();
    auto& v=play.view;
    auto t=state.clock.elapsed;
    bool wasReading=v.reading;
    v.timer=s.label;
    v.meditation=s.mode==Mode::Meditate;
    v.guiding=s.guide;
    v.breath=s.pulse;
    v.resting=s.resting||s.mode==Mode::Sleep||s.mode==Mode::Rest;
    v.reading=s.active&&!v.meditation&&!v.resting;
    v.pausedReading=s.paused&&v.reading;
    if(v.reading&&!wasReading){v.opened=t;v.pageDue=-1;v.studyPhase=0;}
    int activity=s.mode==Mode::Sleep?5:v.meditation?4:v.resting?3:s.mode==Mode::Read?2:
        v.reading?1:v.game.running?2:v.game.drink?3:0;
    audio.update(v.zone,v.light,v.rain,activity,!available||(p.hidden&&!state.settings.keepAudio),v.game.drink);
    if(event!=focus::Event::None){
        v.wake=t;
        if(s.chime)audio.cue(3);
        if(event==focus::Event::Done&&s.showTimer&&!p.hidden)play.tell(L"这一段结束了，舒展一下吧",t);
    }
    if(v.biteAt!=biteCue){
        if(p.visible()&&!p.manual&&t-v.biteAt<.35&&v.activity==life::Snack)audio.cue(7+v.pet);
        biteCue=v.biteAt;
    }
    if(v.pageAt!=pageCue){
        if(p.visible()&&!p.manual&&t-v.pageAt<.35)audio.cue(5);
        pageCue=v.pageAt;
    }
}
void App::sync(){
    if(!surface)return;
    activities();play.update(state,true);
    if(!p.hit()&&play.view.activity==life::Offer)play.view.activity=life::Free;
    if(pressed==life::Food&&play.view.activity!=life::Offer)releaseFood();
    if(!p.hit()&&dragging){
        dragging=play.view.dragged=false;ReleaseCapture();state.layout=true;
    }
    if(p.hit())hitRegion();
    surface->show(hit,p,g);
    tray.update(surface->gpu,p,store.readOnly);
    state.clock.resume(now());
}
void App::save(){
    if(!state.dirty)return;
    state.dirty=false;
    if(!store.save(state.settings)){
        store.log("settings write unavailable");
        if(surface)tray.update(surface->gpu,p,true);
    }
}
void App::layout(){
    auto target=selectScreen(state.settings.monitor);
    int dpi=dpiFor(control,target);
#ifdef SLOWDESK_PROBE
    dpi=96;
#endif
    Geometry next=place(state.settings,target.work,dpi);
    const bool compactMode=state.settings.compactMode();
    if(!surface||surface->scene->compact!=compactMode||state.rebuild||state.reload||next.scale!=g.scale||state.wantGpu!=surface->gpu){
        auto create=[&](bool gpu){
            auto fresh=std::make_unique<Surface>();
            if(!state.reload&&surface&&surface->scene->compact==compactMode&&g.scale==next.scale){
                fresh->scene=surface->scene;
                fresh->assets=surface->assets;
            }else{
                fresh->scene=std::make_shared<Scene>(next.scale,play.view.zone,compactMode);
                if(!compactMode&&(!safe||state.reload))fresh->assets=loadOverrides(*fresh->scene,assets);
            }
#ifdef SLOWDESK_PROBE
            if(gpu&&inject==1){inject=0;throw E_FAIL;}
            if(!gpu&&inject==3){inject=0;throw E_FAIL;}
#endif
            fresh->create(control,factory,next,gpu);
            fresh->scene->prepare(play.view);
            auto hr=fresh->draw(next,state.clock.elapsed,state.clock.elapsed-state.lastPet);
            if(FAILED(hr))throw hr;
            return fresh;
        };
        std::unique_ptr<Surface> candidate;
        try{candidate=create(state.wantGpu);}
        catch(...){
            if(!state.wantGpu)throw;
            ++errors;factory.trim();state.wantGpu=false;fallback=true;
            store.log("B initialization failed; retry A");
            candidate=create(false);
        }
        hitX=-100;
        if(candidate->gpu){fallback=false;trimAt=0;}
        else if(surface&&surface->gpu)trimAt=now()+5;
        if(candidate->assets.rejected)store.log("invalid PNG; built-in replacement");
        if(state.reload){safe=false;store.log("assets reloaded");}
        if(!surface||surface->gpu!=candidate->gpu)store.log(candidate->gpu?"renderer B":"renderer A");
        surface.swap(candidate);
        play.view.externalGarden=surface->scene->customGround;
        ++frames;refresh=false;
    }
    screen=target;g=next;p.full=fullscreen(screen.handle,control);
    state.layout=state.rebuild=state.reload=false;
    retryAt=0;layoutFailures=0;sync();save();
}
void App::render(double t){
    auto& clock=state.clock;
    int fps=cadence();
    if(!p.visible()||(!refresh&&(!fps||frozen||t<clock.next)))return;
    if(!refresh&&fps)worst=std::max(worst,t-clock.last);
    if(!frozen)clock.tick(t,fps);
    play.animate(clock.elapsed,dragging||clock.elapsed-state.lastPet<1.4);
    if(pressed==life::Food&&play.view.activity!=life::Offer)releaseFood();
    if(p.hit())hitRegion();
    surface->scene->prepare(play.view);
    HRESULT result=surface->draw(g,clock.elapsed,clock.elapsed-state.lastPet);
#ifdef SLOWDESK_PROBE
    if(inject==2){result=E_FAIL;inject=0;}
#endif
    if(FAILED(result)){
        ++errors;
        if(surface->gpu){
            factory.trim();state.wantGpu=false;fallback=true;
            store.log("B presentation failed; fallback to A");
        }else{
            store.log("A presentation failed; rebuilding");
            if(++failures>2)throw result;
        }
        state.layout=state.rebuild=true;return;
    }
    ++frames;failures=0;refresh=false;
}
void App::run(){
    state.load(store.load());store.begin();safe=store.interrupted;
    play.style(state.settings);play.start();
    if(play.save.blocked)store.log("garden save protected");
    if(play.restored)store.log("garden mirror recovery");
    HINSTANCE instance=GetModuleHandleW(nullptr);
    control=CreateWindowExW(WS_EX_TOOLWINDOW,controller,L"SlowDesk",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,this);
    hit=CreateWindowExW(floating,L"SlowDesk.Pet",L"SlowDesk",WS_POPUP,0,0,1,1,control,nullptr,instance,this);
    if(!control||!hit||!SetLayeredWindowAttributes(hit,0,1,LWA_ALPHA))throw E_FAIL;
    if(!WTSRegisterSessionNotification(control,NOTIFY_FOR_THIS_SESSION))store.log("session notifications unavailable");
    power=RegisterPowerSettingNotification(control,&GUID_CONSOLE_DISPLAY_STATE,DEVICE_NOTIFY_WINDOW_HANDLE);
    if(!power)store.log("display notifications unavailable");
    tray.init(control);
    layout();
    while(!state.quit){
        MSG msg{};
        for(int i=0;i<128&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i){
            if(msg.message==WM_QUIT){state.quit=true;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(state.quit)break;
        activities();play.update(state);
        if(play.popup!=life::None){
            int spot=play.popup;play.popup=life::None;
            SetTimer(control,27,1000,nullptr);
            int id=objectMenu(control,play,spot);
            KillTimer(control,27);
            play.update(state,true,true);
            if(id&&p.hit())command(id);
            state.clock.resume(now());continue;
        }
        if(showMenu){
            showMenu=false;
            SetTimer(control,27,1000,nullptr);
            int id=tray.menu(state.settings,p,surface->renderer->device(),surface->gpu,
                             store.readOnly,surface->assets,safe,store.recovered,fallback,play,study,audio);
            KillTimer(control,27);
            play.update(state,true,true);
            if(id)command(id);
            state.clock.resume(now());continue;
        }
        if(state.layout&&now()>=retryAt){
            try{layout();}
            catch(...){
                ++errors;store.log("surface refresh failed; retaining previous surface");
                if(++layoutFailures>2)throw;
                retryAt=now()+1;
            }
        }
        if(!state.layout)save();
        double t=now();
        if(t>=nextCheck){
            if(trimAt&&t>=trimAt){factory.trim();trimAt=0;}
            bool full=fullscreen(screen.handle,control);
            if(full!=p.full){p.full=full;sync();}
            if(!tray.added){
                tray.update(surface->gpu,p,store.readOnly);
                if(!missingSince)missingSince=t;
                if(!tray.added&&t-missingSince>30)throw E_FAIL;
            }else missingSince=0;
            auto& v=play.view;
            LASTINPUTINFO input{sizeof(input),0};
            bool away=state.settings.sense&&p.visible()&&GetLastInputInfo(&input)&&
                      DWORD(GetTickCount64()-input.dwTime)>180000;
            if(v.sleepy&&!away&&state.settings.sense)v.wake=state.clock.elapsed;
            v.sleepy=away;
            nextCheck=t+.5;
        }
        if(!retryAt)render(t);
        if(state.layout&&!retryAt)continue;
        double due=(p.fps()&&!frozen&&!retryAt)?std::min(nextCheck,state.clock.next):nextCheck;
        DWORD wait=DWORD(std::clamp(ceil((due-now())*1000),0.,500.));
        if(MsgWaitForMultipleObjectsEx(0,nullptr,wait,QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_FAILED)throw E_FAIL;
        ++wakes;
    }
    activities();play.update(state,true);play.flush();study.flush();save();store.finish();
}
App::~App(){
    tray.remove();
    if(power)UnregisterPowerSettingNotification(power);
    if(control)WTSUnRegisterSessionNotification(control);
    surface.reset();
    if(hit)DestroyWindow(hit);
    if(control)DestroyWindow(control);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
    auto mutex=CreateMutexW(nullptr,FALSE,mutexName);
    if(!mutex)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        if(auto w=FindWindowW(controller,nullptr))PostMessageW(w,WM_APP+61,0,0);
        CloseHandle(mutex);return 0;
    }
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 2;
    ULONG_PTR token{};Gdiplus::GdiplusStartupInput startup;
    if(Gdiplus::GdiplusStartup(&token,&startup,nullptr)!=Gdiplus::Ok)return 2;
    for(auto cls:{static_cast<const wchar_t*>(controller),L"SlowDesk.Scene",L"SlowDesk.Pet"}){
        WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=App::proc;wc.lpszClassName=cls;
        wc.hCursor=LoadCursor(nullptr,IDC_HAND);
        if(!wcscmp(cls,L"SlowDesk.Pet"))wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        if(!RegisterClassW(&wc))return 3;
    }
    int rc=0;
    try{
        wchar_t path[32768]{};
        auto length=GetModuleFileNameW(nullptr,path,32768);
        if(!length||length>=32768)throw E_FAIL;
        auto base=fs::path(path).parent_path();
#ifdef SLOWDESK_PROBE
        auto count=GetEnvironmentVariableW(L"SLOWDESK_TEST_DATA",path,32768);
        if(!count||count>=32768)throw E_FAIL;
        base=path;
#else
        (void)args;
#endif
        App app(base);
#ifdef SLOWDESK_PROBE
        app.state.wantGpu=wcsstr(args,L"--gpu")!=nullptr;
#endif
        try{app.run();}catch(...){app.store.log("fatal desktop failure");throw;}
    }catch(...){
        rc=4;
#ifndef SLOWDESK_PROBE
        MessageBoxW(nullptr,L"桌面窗口或托盘不可用。请稍后再试，运行记录在 SlowDeskData 文件夹中。",L"SlowDesk",MB_ICONERROR);
#endif
    }
    Gdiplus::GdiplusShutdown(token);CoUninitialize();CloseHandle(mutex);return rc;
}
