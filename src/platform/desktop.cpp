#include "desktop.hpp"
#include <dwmapi.h>
namespace {
BOOL CALLBACK collect(HMONITOR monitor,HDC,LPRECT,LPARAM data){
    MONITORINFOEXW m{};m.cbSize=sizeof(m);
    if(!GetMonitorInfoW(monitor,&m))return TRUE;
    auto& list=*reinterpret_cast<std::vector<Screen>*>(data);
    const RECT& w=m.rcWork;
    if(w.right<=w.left||w.bottom<=w.top)return TRUE;
    unsigned id=2166136261u;
    for(auto c:m.szDevice){if(!c)break;id=(id^c)*16777619u;}
    try{
        list.push_back({monitor,{w.left,w.top,w.right,w.bottom},int(id&0x7fffffffu),bool(m.dwFlags&MONITORINFOF_PRIMARY)});
    }catch(...){return FALSE;}
    return TRUE;
}
}
std::vector<Screen> screens(){
    std::vector<Screen> result;
    if(!EnumDisplayMonitors(nullptr,nullptr,collect,reinterpret_cast<LPARAM>(&result))||result.empty())throw E_FAIL;
    return result;
}
Screen selectScreen(int id,HMONITOR preferred){
    auto list=screens();
    auto primary=list.front();
    for(auto s:list){
        if(s.primary)primary=s;
        if(preferred?s.handle==preferred:(id&&s.id==id))return s;
    }
    return primary;
}
int dpiFor(HWND control,Screen s){
    auto b=s.work;
    SetWindowPos(control,nullptr,b.left+1,b.top+1,1,1,SWP_NOACTIVATE|SWP_NOZORDER);
    auto dpi=GetDpiForWindow(control);
    return dpi?int(dpi):96;
}
bool fullscreen(HMONITOR monitor,HWND control){
    HWND fg=GetForegroundWindow();
    if(!fg||fg==control||GetWindow(fg,GW_OWNER)==control||fg==GetShellWindow()||fg==GetDesktopWindow()||IsIconic(fg))return false;
    wchar_t cls[128]{};GetClassNameW(fg,cls,128);
    if(!wcscmp(cls,L"Progman")||!wcscmp(cls,L"WorkerW")||!wcscmp(cls,L"Shell_TrayWnd"))return false;
    auto style=GetWindowLongPtrW(fg,GWL_STYLE);
    if(IsZoomed(fg)&&(style&WS_CAPTION)==WS_CAPTION)return false;
    RECT rect{};
    if(FAILED(DwmGetWindowAttribute(fg,DWMWA_EXTENDED_FRAME_BOUNDS,&rect,sizeof(rect))))GetWindowRect(fg,&rect);
    MONITORINFO mi{};mi.cbSize=sizeof(mi);if(!GetMonitorInfoW(monitor,&mi))return false;
    auto m=mi.rcMonitor;
    return covers({rect.left,rect.top,rect.right,rect.bottom},{m.left,m.top,m.right,m.bottom});
}
Surface::~Surface(){
    renderer.reset();
    if(window)DestroyWindow(window);
}
void Surface::create(HWND control,RendererFactory& factory,const Geometry& g,bool useGpu){
    gpu=useGpu;
    auto style=floating|WS_EX_TRANSPARENT|(gpu?WS_EX_NOREDIRECTIONBITMAP:0);
    window=CreateWindowExW(style,L"SlowDesk.Scene",L"SlowDesk",WS_POPUP,g.x,g.y,g.w,g.h,
                           control,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!window)throw E_FAIL;
    if(gpu&&!SetLayeredWindowAttributes(window,0,255,LWA_ALPHA))throw E_FAIL;
    renderer=factory.create(gpu,window,*scene);
}
HRESULT Surface::draw(const Geometry& g,double elapsed,double sincePet){
    scene->update(elapsed,sincePet);
    return renderer->draw(*scene,{g.x,g.y});
}
void Surface::show(HWND hit,const Policy& p,const Geometry& g)const{
    if(!p.hit())ShowWindow(hit,SW_HIDE);
    if(!p.visible()){ShowWindow(window,SW_HIDE);return;}
    SetWindowPos(window,HWND_TOPMOST,g.x,g.y,g.w,g.h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    if(p.hit())SetWindowPos(hit,HWND_TOPMOST,g.x,g.y,g.w,g.h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void Surface::move(HWND hit,const Geometry& g)const{
    constexpr UINT flags=SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE;
    SetWindowPos(window,nullptr,g.x,g.y,0,0,flags);
    SetWindowPos(hit,nullptr,g.x,g.y,0,0,flags);
}
