#include "focus.hpp"
#include "storage/atomic.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace focus {
namespace {
using Number=std::int64_t;
using std::to_wstring;
constexpr Number msPerSecond=1000, maxHistory=1'000'000'000'000LL;

Number currentMillis(){
    ULONGLONG time{};
    QueryUnbiasedInterruptTime(&time); // Monotonic, excludes sleep and hibernation.
    return Number(time/10000);
}
int dayCode(const SYSTEMTIME& t){return t.wYear*10000+t.wMonth*100+t.wDay;}
bool counts(Mode m){return m>=Mode::Study&&m<=Mode::Free;}
const wchar_t* title(Mode mode){
    constexpr const wchar_t* titles[]={L"慢慢岛",L"自习",L"阅读",L"工作",L"写作",L"深度专注",
                                        L"自由计时",L"休息",L"静心",L"安眠"};
    return titles[int(mode)];
}
std::wstring two(Number value){return (value<10?L"0":L"")+to_wstring(value);}
std::wstring duration(Number sec){
    return (sec>=3600?to_wstring(sec/3600)+L":":L"")+two(sec/60%60)+L":"+two(sec%60);
}
std::wstring summary(const State& s){
    auto text=std::wstring(title(s.mode))+L"  "+duration(s.remaining>=0?s.remaining:s.elapsed);
    if(s.rounds>1)text+=L"  ·  "+to_wstring(s.round)+L"/"+to_wstring(s.rounds);
    return s.paused?L"暂停  ·  "+text:text;
}
std::uint32_t checksum(const std::string& data){
    std::uint32_t code=2166136261u;
    for(unsigned char c:data)code=(code^c)*16777619u;
    return code;
}
}

bool Companion::Plan::valid() const{
    return study>=1&&study<=240&&rest>=0&&rest<=120&&rounds>=1&&rounds<=12&&
           calm>=1&&calm<=240&&inhale>=2&&inhale<=15&&exhale>=2&&exhale<=15;
}
std::string Companion::Record::encode() const{
    auto& p=plan; auto& r=session;
    std::ostringstream out;
    out<<"SlowDeskFocus 1\n"<<revision<<' '<<total<<'\n'
        <<p.study<<' '<<p.rest<<' '<<p.rounds<<' '<<p.calm<<' '<<p.inhale<<' '<<p.exhale
        <<' '<<p.timer<<' '<<p.guide<<' '<<p.chime<<'\n'
        <<int(r.mode)<<' '<<r.work<<' '<<r.rest<<' '<<r.rounds<<' '<<r.round<<' '<<r.onBreak<<' '<<r.ms<<'\n';
    for(auto day:days)out<<day.date<<' '<<day.seconds<<'\n';
    out<<checksum(out.str())<<'\n';
    return out.str();
}
bool Companion::Record::decode(const std::string& data){
    if(!data.starts_with("SlowDeskFocus 1\n"))return false;
    std::istringstream in(data);
    in.ignore(64,'\n');
    int mode{};
    auto& p=plan;auto& r=session;
    if(!(in>>revision>>total>>p.study>>p.rest>>p.rounds>>p.calm>>p.inhale>>p.exhale
          >>p.timer>>p.guide>>p.chime>>mode>>r.work>>r.rest>>r.rounds>>r.round>>r.onBreak>>r.ms))return false;
    if(revision<1||revision>=maxHistory||total<0||total>maxHistory||!p.valid()||
       mode<0||mode>int(Mode::Sleep)||r.work<0||r.work>14400||r.rest<0||r.rest>7200||
       r.rounds<1||r.rounds>12||r.round<1||r.round>r.rounds||r.ms<0||r.ms>2'000'000'000'000LL||
       (r.onBreak&&(!r.rest||!r.work))||(r.limit()&&r.ms>=r.limit()*msPerSecond))return false;
    r.mode=Mode(mode);
    if((!r.work&&(r.rest||r.rounds!=1))||(r.mode==Mode::Idle&&(r.work||r.ms)))return false;
    Number sum=0;
    for(auto& day:days){
        if(!(in>>day.date>>day.seconds)||day.seconds<0||day.seconds>maxHistory||
           day.date<0||day.date>99991231||bool(day.seconds)!=bool(day.date))return false;
        sum+=day.seconds;
    }
    return sum<=total&&encode()==data;
}
void Companion::load() noexcept{
    try{
        std::filesystem::create_directories(root);
        if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
        original=localfile::read(root/"focus.dat");
        backup=localfile::read(root/"focus.bak");
        if(!original&&!backup)return;
        auto restore=[](const std::optional<std::string>& bytes,Record& record){
            if(!bytes)return false;
            if(bytes->starts_with("SlowDeskFocus ")&&!bytes->starts_with("SlowDeskFocus 1\n"))throw E_FAIL;
            return record.decode(*bytes);
        };
        Record a,b;
        const bool primary=restore(original,a),mirror=restore(backup,b);
        if(!primary&&!mirror)throw E_FAIL;
        if(primary&&mirror&&a.revision==b.revision&&original!=backup)throw E_FAIL;
        rec=primary&&(!mirror||a.revision>=b.revision)?a:b;
        recovered=original!=backup;
        dirty=recovered;
        manual=rec.session.mode!=Mode::Idle; // No offline focus credit or automatic restarts.
    }catch(...){view.readOnly=true;}
}
void Companion::flush() noexcept{
    if(!dirty||view.readOnly)return;
    try{
        auto file=root/"focus.dat",bak=root/"focus.bak";
        if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
        localfile::File lock{CreateFileW((root/"focus.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
        if(lock.h==INVALID_HANDLE_VALUE||localfile::read(file)!=original||localfile::read(bak)!=backup)
            throw E_ACCESSDENIED;
        ++rec.revision;
        auto data=rec.encode();
        if(!localfile::replace(file,data))throw E_FAIL;
        original=data;
        if(!localfile::replace(bak,data))throw E_FAIL;
        backup=std::move(data);
        dirty=false;unwritten=0;
    }catch(...){view.readOnly=true;}
}
Companion::Companion(const std::filesystem::path& dir):root(dir){
    load();
    SYSTEMTIME local{};GetLocalTime(&local);today=dayCode(local);
    previous=currentMillis();
    refresh();
}

void Companion::begin(Mode mode,int work,int rest,int rounds){
    rec.session={mode,work,rest,rounds};
    manual=false;
    dirty=true;
}
void Companion::credit(int seconds){
    if(seconds<=0)return;
    auto& days=rec.days;
    auto it=std::find_if(days.begin(),days.end(),[&](auto d){return d.date==today;});
    if(it==days.end())it=days.end()-1;
    auto saved=it->date==today?it->seconds:0;
    std::move_backward(days.begin(),it,it+1);
    days.front()={today,saved+seconds};
    rec.total+=seconds;
}
void Companion::refresh(){
    auto& r=rec.session;auto& p=rec.plan;
    view.mode=r.onBreak?Mode::Rest:r.mode;
    view.active=r.mode!=Mode::Idle;
    view.paused=view.active&&(manual||!available);
    view.resting=r.onBreak;
    view.showTimer=p.timer;view.chime=p.chime;
    view.guide=p.guide&&view.mode==Mode::Meditate;
    view.round=r.round;view.rounds=r.rounds;
    view.elapsed=int(r.ms/msPerSecond);
    view.remaining=r.limit()?r.limit()-view.elapsed:-1;
    view.total=rec.total;view.today=0;
    for(auto day:rec.days)if(day.date==today)view.today=day.seconds;
    view.label=view.active&&p.timer?summary(view):L"";
}
Event Companion::next(){
    auto& r=rec.session;
    r.ms=0;
    dirty=true;
    if(!r.onBreak&&r.rest){r.onBreak=true;return Event::Break;}
    if(r.round<r.rounds){r.onBreak=false;++r.round;return Event::Resume;}
    begin(Mode::Idle);
    return Event::Done;
}
void Companion::step(Time millis,Event& event){
    auto& r=rec.session;
    while(millis>0&&r.mode!=Mode::Idle){
        Time length=r.limit()?r.limit()*msPerSecond:2'000'000'000'000LL;
        Time amount=std::min(millis,length-r.ms);
        if(!r.onBreak&&counts(r.mode))credit(int((r.ms+amount)/msPerSecond-r.ms/msPerSecond));
        r.ms+=amount;
        millis-=amount;
        dirty=true;unwritten+=amount;
        if(r.ms>=length)event=next();
    }
}
Event Companion::tick(Time millis,bool enabled){
    Event event=Event::None;
    const bool changed=available!=enabled;
    available=enabled;
    if(!view.active&&!changed)return event;
    auto old=rec.session.ms/msPerSecond;
    if(available&&!manual&&view.active)step(millis,event);
    if(changed||event!=Event::None||old!=rec.session.ms/msPerSecond)refresh();
    if(view.guide){
        auto& p=rec.plan;
        const auto seconds=rec.session.ms%((p.inhale+p.exhale)*1000)/1000.;
        const auto t=seconds<=p.inhale?seconds/p.inhale:1.-(seconds-p.inhale)/p.exhale;
        view.pulse=t*t*(3.-2.*t);
    }else view.pulse=0;
    if(unwritten>=30000||event!=Event::None||changed)flush();
    return event;
}
Event Companion::update(bool enabled){
    const auto now=currentMillis();
    const auto delta=std::max<Time>(0,now-previous);
    const bool secondChanged=now/1000!=previous/1000;
    previous=now;
    // Only wall-calendar attribution depends on the local date. Elapsed time never does.
    if(secondChanged||enabled!=available){
        SYSTEMTIME local{};GetLocalTime(&local);
        const auto day=dayCode(local);
        if(day!=today){today=day;refresh();}
    }
    return tick(available?delta:0,enabled);
}
Event Companion::advance(int seconds,bool enabled){
    previous=currentMillis();
    return tick(Time(std::clamp(seconds,0,86400))*msPerSecond,enabled);
}
bool Companion::setPlan(int study,int rest,int rounds,int calm,int inhale,int exhale){
    auto p=rec.plan;
    p.study=study;p.rest=rest;p.rounds=rounds;
    p.calm=calm;p.inhale=inhale;p.exhale=exhale;
    if(!p.valid())return false;
    rec.plan=p;
    dirty=true;
    refresh();flush();
    return true;
}

namespace {
void add(HMENU menu,int id,const std::wstring& label,bool checked=false){
    AppendMenuW(menu,MF_STRING|(id?0:MF_GRAYED)|(checked?MF_CHECKED:0),id,label.c_str());
}
void separator(HMENU menu){AppendMenuW(menu,MF_SEPARATOR,0,nullptr);}
HMENU sub(HMENU root,const std::wstring& label){
    HMENU menu=CreatePopupMenu();
    if(!menu||!AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),label.c_str())){
        if(menu)DestroyMenu(menu);
        throw E_FAIL;
    }
    return menu;
}
}
void Companion::menu(HMENU rootMenu) const{
    auto& p=rec.plan;
    auto h=sub(rootMenu,view.active&&p.timer?summary(view):L"自习与放松");
    if(view.readOnly)add(h,0,L"计时存档受保护 · 仅本次有效");
    else if(recovered)add(h,0,L"已从本地副本恢复计时");
    if(view.active){
        add(h,0,summary(view));
        add(h,2020,manual?L"继续计时":L"暂停计时");
        if(rec.session.limit())add(h,2022,view.resting?L"跳过本轮休息":L"跳过当前时段");
        add(h,2021,L"提前结束");
        separator(h);
        add(h,0,L"选择新活动将结束当前计时");
    }
    auto study=sub(h,L"自习陪伴");
    auto rounds=L"   × "+to_wstring(p.rounds)+L" 轮";
    add(study,2000,L"自习 25 分钟  +  休息 5 分钟"+rounds);
    add(study,2001,L"自习 50 分钟  +  休息 10 分钟"+rounds);
    add(study,2002,L"深度专注 90 分钟");
    add(study,2007,L"自定 "+to_wstring(p.study)+L" + "+to_wstring(p.rest)+L" 分钟"+rounds);
    auto count=sub(study,L"番茄钟轮数   ·   "+to_wstring(p.rounds));
    for(int i=1;i<=12;++i)add(count,2030+i,to_wstring(i)+L" 轮",p.rounds==i);
    separator(study);
    add(study,0,L"以下活动正向计时，手动结束");
    add(study,2004,L"阅读陪伴");add(study,2005,L"工作陪伴");add(study,2006,L"写作陪伴");
    add(study,2003,L"自由计时");
    add(study,2026,L"自定义时长与节奏…");

    auto calm=sub(h,L"冥想与放松");
    add(calm,2010,L"1 分钟   ·   放空");
    add(calm,2011,L"3 分钟   ·   呼吸放松");
    add(calm,2012,L"5 分钟   ·   静心冥想");
    add(calm,2013,L"10 分钟   ·   安静休息");
    add(calm,2014,L"15 分钟   ·   自然观景");
    add(calm,2015,L"自定冥想   ·   "+to_wstring(p.calm)+L" 分钟");
    add(calm,2016,L"自由放松   ·   不限时");
    add(calm,2017,L"安眠陪伴   ·   不限时");
    separator(calm);
    add(calm,2024,L"花朵引导   ·   吸 "+to_wstring(p.inhale)+L" 秒，呼 "+to_wstring(p.exhale)+L" 秒",p.guide);
    add(calm,2026,L"自定义时长与节奏…");

    separator(h);
    auto history=sub(h,L"今日专注   ·   "+duration(view.today));
    add(history,0,L"累计专注   "+duration(view.total));
    add(history,0,L"包含自习、工作、阅读、写作与自由计时");
    if(rec.days[0].seconds){
        separator(history);
        add(history,0,L"最近有记录的 14 天");
        for(auto [date,sec]:rec.days)if(sec){
            auto label=to_wstring(date/10000)+L"/"+two(date/100%100)+L"/"+two(date%100);
            add(history,0,label+L"      "+duration(sec));
        }
    }
    add(h,2023,L"显示桌面计时",p.timer);
    add(h,2025,L"时段结束提示音",p.chime);
    add(h,2026,L"自定义时长与节奏…");
}

bool Companion::command(int id,HWND owner){
    auto& p=rec.plan;
    switch(id){
    case 2000:begin(Mode::Study,25*60,5*60,p.rounds);break;
    case 2001:begin(Mode::Study,50*60,10*60,p.rounds);break;
    case 2002:begin(Mode::Deep,90*60);break;
    case 2003:begin(Mode::Free);break;
    case 2004:begin(Mode::Read);break;
    case 2005:begin(Mode::Work);break;
    case 2006:begin(Mode::Write);break;
    case 2007:begin(Mode::Study,p.study*60,p.rest*60,p.rounds);break;
    case 2010:begin(Mode::Meditate,60);break;
    case 2011:begin(Mode::Meditate,180);break;
    case 2012:begin(Mode::Meditate,300);break;
    case 2013:begin(Mode::Rest,600);break;
    case 2014:begin(Mode::Meditate,900);break;
    case 2015:begin(Mode::Meditate,p.calm*60);break;
    case 2016:begin(Mode::Meditate);break;
    case 2017:begin(Mode::Sleep);break;
    case 2020:if(view.active)manual=!manual;break;
    case 2021:begin(Mode::Idle);break;
    case 2022:if(view.active&&rec.session.limit())next();break;
    case 2023:p.timer=!p.timer;break;
    case 2024:p.guide=!p.guide;break;
    case 2025:p.chime=!p.chime;break;
    case 2026:options(owner);return true;
    default:
        if(id<2031||id>2042)return false;
        p.rounds=id-2030;
    }
    if(id>=2000&&id<=2022)previous=currentMillis();
    dirty=true;
    refresh();tick(0,available);flush();
    return true;
}

namespace {
// Build a standard Win32 dialog template in dialog units. No registration, timer thread
// or process-wide subclassing; only created for the explicit custom-settings action.
struct Template {
    std::vector<WORD> words;
    void text(std::wstring_view value){
        for(auto c:value)words.push_back(WORD(c));
        words.push_back(0);
    }
    void number(DWORD value){words.push_back(LOWORD(value));words.push_back(HIWORD(value));}
    void bounds(WORD x,WORD y,WORD w,WORD h){words.insert(words.end(),{x,y,w,h});}
    void control(WORD cls,WORD id,const wchar_t* label,WORD x,WORD y,WORD w,WORD h,DWORD style=0,DWORD ex=0){
        if(words.size()%2)words.push_back(0);
        number(WS_CHILD|WS_VISIBLE|style);number(ex);
        bounds(x,y,w,h);
        words.insert(words.end(),{id,0xffff,cls});
        text(label);words.push_back(0);
    }
    Template(){
        words.reserve(768);
        number(WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_SETFONT|DS_MODALFRAME|DS_CENTER);
        number(0);
        words.push_back(22);
        bounds(0,0,252,222);
        words.push_back(0);words.push_back(0);
        text(L"慢慢岛    ·    自定义时长与节奏");
        words.push_back(10);text(L"Microsoft YaHei UI");
        control(0x82,0xffff,L"保存后，在菜单选择自定自习或自定冥想。",13,11,228,14);
        constexpr const wchar_t* labels[]={L"专注时长",L"每轮休息",L"番茄钟轮数",L"冥想时长",L"吸气",L"呼气"};
        constexpr const wchar_t* hints[]={L"1 – 240 分钟",L"0 – 120 分钟",L"1 – 12 轮",L"1 – 240 分钟",L"2 – 15 秒",L"2 – 15 秒"};
        for(int i=0;i<6;++i){
            int y=31+i*21+(i>=3?6:0);
            control(0x82,0xffff,labels[i],15,WORD(y+3),64,14);
            control(0x81,WORD(100+i),L"",86,WORD(y),52,16,WS_TABSTOP|ES_NUMBER|ES_CENTER,WS_EX_CLIENTEDGE);
            control(0x82,0xffff,hints[i],149,WORD(y+3),90,14);
        }
        control(0x82,120,L"时长从下次开始生效。呼吸节奏立即更新。",13,166,230,18);
        control(0x80,IDOK,L"保存",112,190,60,21,WS_TABSTOP|BS_DEFPUSHBUTTON);
        control(0x80,IDCANCEL,L"取消",179,190,60,21,WS_TABSTOP|BS_PUSHBUTTON);
    }
};
}
INT_PTR CALLBACK Companion::edit(HWND dlg,UINT message,WPARAM w,LPARAM l){
    if(message==WM_INITDIALOG){
        auto* p=reinterpret_cast<Plan*>(l);
        SetWindowLongPtrW(dlg,DWLP_USER,l);
        const int values[]={p->study,p->rest,p->rounds,p->calm,p->inhale,p->exhale};
        for(int i=0;i<6;++i){
            SendDlgItemMessageW(dlg,100+i,EM_SETLIMITTEXT,3,0);
            SetDlgItemInt(dlg,100+i,values[i],FALSE);
        }
        return TRUE;
    }
    if(message==WM_CLOSE){EndDialog(dlg,IDCANCEL);return TRUE;}
    if(message!=WM_COMMAND)return FALSE;
    if(LOWORD(w)==IDCANCEL){EndDialog(dlg,IDCANCEL);return TRUE;}
    if(LOWORD(w)!=IDOK)return FALSE;
    auto p=reinterpret_cast<Plan*>(GetWindowLongPtrW(dlg,DWLP_USER));
    int* fields[]={&p->study,&p->rest,&p->rounds,&p->calm,&p->inhale,&p->exhale};
    constexpr int minVal[]={1,0,1,1,2,2},maxVal[]={240,120,12,240,15,15};
    for(int i=0;i<6;++i){
        BOOL translated=FALSE;
        int value=int(GetDlgItemInt(dlg,100+i,&translated,FALSE));
        if(!translated||value<minVal[i]||value>maxVal[i]){
            SetDlgItemTextW(dlg,120,L"请输入右侧范围内的整数。");
            SetFocus(GetDlgItem(dlg,100+i));SendDlgItemMessageW(dlg,100+i,EM_SETSEL,0,-1);
            return TRUE;
        }
        *fields[i]=value;
    }
    EndDialog(dlg,IDOK);return TRUE;
}
bool Companion::options(HWND owner){
    Template form;
    auto p=rec.plan;
    auto code=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),
        reinterpret_cast<const DLGTEMPLATE*>(form.words.data()),owner,edit,reinterpret_cast<LPARAM>(&p));
    if(code!=IDOK)return false;
    return setPlan(p.study,p.rest,p.rounds,p.calm,p.inhale,p.exhale);
}
} // namespace focus
