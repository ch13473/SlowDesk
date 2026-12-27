#include "desktop.hpp"
#include "audio/sound.hpp"
#include "focus/focus.hpp"
void Tray::init(HWND w){
    info.cbSize=sizeof(info);info.hWnd=w;info.uID=1;info.uCallbackMessage=trayMsg;
    info.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    info.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1));
}
void Tray::update(bool gpu,const Policy& p,bool readOnly){
    const auto mode=p.focus?L"专注":!p.visible()?L"已隐藏":p.manual?L"已暂停":p.interactive?L"互动":L"安静穿透";
    swprintf_s(info.szTip,L"SlowDesk  ·  %s  ·  %s%s",gpu?L"B":L"A",mode,readOnly?L"  ·  设置只读":L"");
    added=Shell_NotifyIconW(NIM_MODIFY,&info)||Shell_NotifyIconW(NIM_ADD,&info);
}
void Tray::remove(){
    if(info.hWnd)Shell_NotifyIconW(NIM_DELETE,&info);
    added=false;
}
int Tray::menu(const Settings& s,const Policy& p,const std::wstring& device,bool gpu,
               bool readOnly,AssetReport assets,bool safe,bool recovered,bool fallback,const life::Play& play,const focus::Companion& study,sound::Engine& audio){
    auto displays=screens();
    HMENU root=CreatePopupMenu();
    if(!root)return 0;
    struct Owner {HMENU h;~Owner(){DestroyMenu(h);}} owner{root};
    auto sub=[&](const wchar_t* name){
        HMENU h=CreatePopupMenu();
        if(!h||!AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(h),name)){
            if(h)DestroyMenu(h);
            throw E_FAIL;
        }
        return h;
    };
    auto add=[](HMENU m,int id,const std::wstring& text,bool checked=false){
        AppendMenuW(m,MF_STRING|(checked?MF_CHECKED:0)|(id?0:MF_GRAYED),id,text.c_str());
    };
    auto sep=[&](){AppendMenuW(root,MF_SEPARATOR,0,nullptr);};
    add(root,0,L"SlowDesk  1.0 RC2   ·   "+std::wstring(p.full?L"全屏避让":p.focus?L"专注":p.hidden?L"隐藏":p.manual?L"暂停":p.interactive?L"互动":L"安静穿透"));
    if(readOnly)add(root,0,L"设置只读，改动仅本次有效");
    if(recovered)add(root,0,L"已从备份或默认值恢复设置");
    if(fallback)add(root,0,L"B 不可用，已切回 A");
    if(safe)add(root,0,L"上次意外中断，已用内置素材");
    if(assets.rejected)add(root,0,L"部分素材无效，已用内置图替代");
    sep();
    if(p.focus||p.hidden)add(root,13,L"恢复显示");
    add(root,1,p.interactive?L"切换到安静穿透":L"开启互动 · 可拖动伙伴");
    add(root,2,p.manual?L"继续动画":L"暂停动画");
    add(root,3,p.hidden?L"取消隐藏":L"临时隐藏画面");
    add(root,11,p.focus?L"结束专注":L"勿扰 · 隐藏并暂停",p.focus);
    sep();
    auto scenes=sub(L"快速体验 · 保留声音开关");
    if(study.state().active)add(scenes,0,L"开始新计时会替换当前时段");
    add(scenes,1500,L"安静办公  ·  只留麦芽");
    add(scenes,1501,L"雨夜自习  ·  50 + 10 分钟");
    add(scenes,1502,L"树下呼吸  ·  3 分钟");
    add(scenes,1503,L"午后咖啡  ·  5 分钟");
    auto form=sub(L"桌面显示");
    int k=430;
    for(auto label:{L"完整慢慢岛",L"只留桌宠",L"桌宠与小物件",L"只看风景",L"保持隐藏"}){
        add(form,k,label,k==434?s.invisible:!p.hidden&&s.form==k-430);++k;
    }
    AppendMenuW(form,MF_SEPARATOR,0,nullptr);
    add(form,435,L"原地陪伴 · 减少散步",s.restricted);
    add(form,436,L"离开 3 分钟后打盹 · 只读空闲时长",s.sense);
    add(form,437,L"手动隐藏后继续播放声音",s.keepAudio);
    add(form,438,L"居中放大 · 仅本次",s.immersive);
    study.menu(root);
    audio.menu(root);
    gardenMenus(sub(L"伙伴、风景与花园"),play);sep();
    auto size=sub(L"大小");
    for(int z:zooms)add(size,z,std::to_wstring(z)+L"%",s.zoom==z);
    auto position=sub(L"位置与显示器");
    int id=20;
    for(auto label:{L"左上角",L"右上角",L"左下角",L"右下角"}){
        add(position,id,label,s.corner==id-19);++id;
    }
    AppendMenuW(position,MF_SEPARATOR,0,nullptr);
    add(position,6,L"回到主屏右下角");
    id=300;
    bool present=!s.monitor;
    for(auto d:displays){
        if(d.id==s.monitor)present=true;
        auto b=d.work;
        auto label=std::wstring(d.primary?L"主屏  ":L"扩展屏  ")+std::to_wstring(b.right-b.left)+L" × "+std::to_wstring(b.bottom-b.top);
        add(position,id++,label,s.monitor?s.monitor==d.id:d.primary);
    }
    if(!present)add(position,0,L"原显示器已断开，暂用主屏");
    auto rate=sub(L"帧率");
    id=30;
    for(int n:idleRates)add(rate,id++,L"安静   "+std::to_wstring(n)+L" FPS",s.idle==n);
    AppendMenuW(rate,MF_SEPARATOR,0,nullptr);
    for(int n:activeRates)add(rate,id++,L"互动   "+std::to_wstring(n)+L" FPS",s.active==n);
    AppendMenuW(rate,MF_SEPARATOR,0,nullptr);
    add(rate,35,L"自适应省电  ·  闲时 8 / 12 FPS",s.eco);
    auto tech=sub(L"渲染与素材");
    add(tech,0,device);
    add(tech,4,L"A  ·  CPU 分层窗口",!gpu);
    add(tech,5,L"B  ·  GPU 合成（本次运行）",gpu);
    AppendMenuW(tech,MF_SEPARATOR,0,nullptr);
    add(tech,0,L"外部素材   "+std::to_wstring(assets.loaded)+L" / 10");
    add(tech,12,L"重新加载素材");
    add(root,8,L"恢复默认设置");
    sep();add(root,7,L"退出 SlowDesk");
    POINT pt{};GetCursorPos(&pt);SetForegroundWindow(info.hWnd);
    int selected=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,pt.x,pt.y,0,info.hWnd,nullptr);
    PostMessageW(info.hWnd,WM_NULL,0,0);
    if(selected>=300 && size_t(selected-300)<displays.size())return -displays[selected-300].id;
    return selected;
}
