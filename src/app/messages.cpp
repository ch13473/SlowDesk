#include "app.hpp"
#include <windowsx.h>
#include <wtsapi32.h>
#include <powersetting.h>
void App::command(int id){
    if(id!=35)engage();
    if(id>=1500&&id<=1503){
        // Quick scenes never enable or override the user's audio settings.
        command(id==1500?431:id==1501?432:430);
        command(410);
        if(id==1501||id==1502)command(2021);
        if(id==1500){if(!state.settings.restricted)command(435);return;}
        if(state.settings.restricted)command(435);
        if(id==1501){command(400);command(1202);command(1213);command(2001);}
        if(id==1502){command(400);command(1203);command(1211);command(2011);}
        if(id==1503){command(400);command(1201);command(1211);command(life::coffee);}
        return;
    }
    if(id>=4000){SetTimer(control,27,500,nullptr);audio.command(id,control);KillTimer(control,27);activities();return;}
    if(id>=2000){
        SetTimer(control,27,500,nullptr);
        bool accepted=study.command(id,control);
        KillTimer(control,27);
        if(accepted){
            if(id<2020){play.view.activity=life::Free;play.view.wash=-40;}
            activities();refresh=true;
        }
        return;
    }
    if(id>=life::plant){
        auto before=play.view.game.revision;
        play.action(id,state);
        if(before!=play.view.game.revision)audio.cue(id==life::tea||id==life::coffee||id==life::brew?6:id>=life::harvest&&id<life::harvest+4?2:4);
        else if(id==life::activity+life::Boat)audio.cue(11);
        else if(id==life::activity+life::Hello||id==life::activity+life::Come)audio.cue(play.view.pet?4:1);
        return;
    }
    if(id==10&&p.hit()){
        play.view.wash=-40;
        audio.cue(play.view.pet?4:1);
    }
    state.command(id);
    if(id==8||(id>=400&&id<=438)){
        play.style(state.settings);
        if(id!=8&&id<=420){
            const auto& v=play.view;
            if(id>=400&&id<406&&p.hit()&&!v.compact()&&!v.externalGarden){
                play.tell(std::wstring(life::zoneNames[v.zone])+L"  ·  "+life::gestures[v.zone],state.clock.elapsed,2.);
            }else play.tell(std::wstring(life::zoneNames[v.zone])+L"  ·  "+life::petNames[v.pet]+(v.quietView?L"  ·  清静模式":L""),state.clock.elapsed,2.);
        }
        refresh=true;
    }
    if(id==1&&p.hit())play.tell(L"右键伙伴可互动，点日月换天气",state.clock.elapsed,4);
    if(id==1&&!p.hit()){play.hover=life::None;play.note.clear();}
    if(id==12)retryAt=0;
    if(id!=10&&!state.layout&&!state.quit)sync();
}
void App::hitRegion(bool replace){
    const auto& v=play.view;
    const auto cat=v.area(life::Cat);
    const auto bubble=v.area(life::Bubble);
    int variant=((v.externalGarden?6:v.zone)*512)+(v.area(life::GroundApple).w?256:0)+(v.carryingFood?128:0)+(v.activity==life::Offer?(v.right?64:32):0)+v.form*8+4*int(v.table())+2*int(v.meditation)+int(v.quietView);
    if(!replace&&cat.x==hitX&&cat.y==hitY&&minimal==variant&&bubble.x==bubbleLeft&&bubble.y==bubbleTop)return;
    HRGN all=CreateRectRgn(0,0,0,0);
    if(!all)throw E_FAIL;
    for(int i=0;i<life::Spots;i++){
        auto a=v.area(i);
        if(!a.w)continue;
        // A no-activate background window needs a continuous path during a drag.
        // Expand only between snack and muzzle, and restore the holes on release.
        const bool bridge=i==life::Food&&v.carryingFood;
        if(bridge)a={std::min(v.dishX(),v.catX)-18,v.catY-76,90,70};
        auto shape=((!bridge&&i==life::Food)||i==life::Bubble||i==life::Cat||i==life::Pond||i==life::Sky)?CreateEllipticRgn:CreateRectRgn;
        HRGN piece=shape(g.px(a.x),g.px(a.y),g.px(a.x+a.w),g.px(a.y+a.h));
        if(!piece||CombineRgn(all,all,piece,RGN_OR)==ERROR){
            if(piece)DeleteObject(piece);
            DeleteObject(all);throw E_FAIL;
        }
        DeleteObject(piece);
    }
    if(!SetWindowRgn(hit,all,TRUE)){DeleteObject(all);throw E_FAIL;}
    hitX=cat.x;hitY=cat.y;minimal=variant;bubbleLeft=bubble.x;bubbleTop=bubble.y;
}
void App::releaseFood(){
    pressed=life::None;
    play.view.carryingFood=false;
    if(GetCapture()==hit)ReleaseCapture();
    if(p.hit())hitRegion();
}
void App::drop(){
    auto mon=MonitorFromPoint({g.x+g.w/2,g.y+g.h/2},MONITOR_DEFAULTTONEAREST);
    auto target=selectScreen(0,mon);
    int dpi=dpiFor(control,target);
#ifdef SLOWDESK_PROBE
    dpi=96;
#endif
    auto& s=state.settings;
    s.monitor=target.id;
    Geometry shape=place(s,target.work,dpi);
    // Keep the grabbed point fixed when the target display changes DPI.
    int dx=down.x-anchor.x,dy=down.y-anchor.y;
    remember(s,target.work,shape,g.x+dx-shape.px(dx/g.scale),g.y+dy-shape.px(dy/g.scale));
    state.dirty=state.layout=true;
}
LRESULT App::message(HWND w,UINT m,WPARAM u,LPARAM l){
    if(w==control){
        if(m==shellRestart&&shellRestart){tray.added=false;nextCheck=0;return 0;}
#ifdef SLOWDESK_PROBE
        if(m==WM_APP+60)return query(u,l);
#endif
        switch(m){
        case WM_APP+61:command(13);return 0;
        case trayMsg:
            if(l==WM_RBUTTONUP||l==WM_CONTEXTMENU)showMenu=true;
            if(l==WM_LBUTTONUP)command((p.hidden||p.focus)?13:1);
            return 0;
        case WM_TIMER:if(u==27){activities();play.update(state);return 0;}break;
        case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:case WM_DPICHANGED:
            state.layout=true;return 0;
        case WM_WTSSESSION_CHANGE:
            if(u==WTS_SESSION_LOCK||u==WTS_SESSION_UNLOCK){p.locked=u==WTS_SESSION_LOCK;sync();}
            return 0;
        case WM_POWERBROADCAST:
            if(u==PBT_APMSUSPEND)p.asleep=true;
            if(u==PBT_APMRESUMEAUTOMATIC||u==PBT_APMRESUMESUSPEND){p.asleep=false;state.layout=true;}
            if(u==PBT_POWERSETTINGCHANGE&&l){
                auto s=reinterpret_cast<POWERBROADCAST_SETTING*>(l);
                if(s->PowerSetting==GUID_CONSOLE_DISPLAY_STATE&&s->DataLength==sizeof(DWORD))p.displayOff=!s->Data[0];
            }
            sync();return TRUE;
        case WM_QUERYENDSESSION:play.flush();study.flush();save();return TRUE;
        case WM_ENDSESSION:if(u){play.flush();study.flush();save();store.finish();state.quit=true;}return 0;
        case WM_CLOSE:state.quit=true;return 0;
        }
    }
    if(w==hit){
        POINT cur{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        switch(m){
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_LBUTTONDOWN:
            if(!p.hit())return 0;
            engage();
            pressed=play.view.spot(int(cur.x/g.scale),int(cur.y/g.scale));
            if(pressed==life::Food){
                auto& v=play.view;
                foodMoved=false;down=cur;
                v.carryingFood=true;v.foodX=v.dishX();v.foodY=v.dishY();
                SetCapture(w);hitRegion();return 0;
            }
            if(pressed!=life::Cat)return 0;
            {
                auto& v=play.view;
                double x=(cur.x/g.scale-v.catX)*(v.right?-1:1);
                v.touch=x>22?2:cur.y/g.scale>v.catY-35&&x>3?1:0;
            }
            ClientToScreen(w,&cur);anchor={g.x,g.y};down=cur;
            pressStart=GetTickCount64();dragging=true;moved=false;SetCapture(w);return 0;
        case WM_MOUSELEAVE:play.hover=life::None;return 0;
        case WM_MOUSEMOVE:
            if(pressed==life::Food){
                auto& v=play.view;
                foodMoved|=abs(cur.x-down.x)+abs(cur.y-down.y)>4;
                if(foodMoved){
                    v.foodX=std::clamp(cur.x/g.scale,14.,v.compact()?274.:466.);
                    v.foodY=std::clamp(cur.y/g.scale,14.,v.compact()?146.:346.);
                }
                return 0;
            }
            if(!dragging){
                engage();
                play.hover=play.view.spot(int(cur.x/g.scale),int(cur.y/g.scale));
                if(play.hover==life::Cat){
                    auto& v=play.view;
                    if(play.observe(state.clock.elapsed,cur.x/g.scale-v.catX))command(10);
                }
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,w,0};TrackMouseEvent(&track);
            }
            if(dragging){
                ClientToScreen(w,&cur);
                LONG dx=cur.x-down.x,dy=cur.y-down.y;
                if(abs(dx)+abs(dy)>3||moved){
                    auto& v=play.view;
                    v.pull=std::clamp((anchor.x+dx-g.x)/(g.scale*9.),-1.,1.);
                    v.movedAt=state.clock.elapsed;
                    if(!moved){v.activity=life::Free;v.wash=-40;v.hello=-1;}
                    moved=v.dragged=true;g.x=anchor.x+dx;g.y=anchor.y+dy;
                    surface->move(hit,g);
                }
            }
            return 0;
        case WM_LBUTTONUP:
            if(pressed==life::Food){
                if(p.hit())play.feed(state.clock.elapsed,cur.x/g.scale,cur.y/g.scale,foodMoved);
                releaseFood();engage();return 0;
            }
            if(dragging){
                dragging=false;ReleaseCapture();
                if(moved){play.view.dragged=false;play.view.dropAt=state.clock.elapsed;drop();}
                else if(p.hit()&&GetTickCount64()-pressStart>=550)command(life::activity+life::Hello);
                else {
                    auto& v=play.view;
                    if(v.touch==2&&!v.asleep)command(life::activity+life::Hello);
                    else if(v.touch==1&&!v.asleep){++state.pets;v.wake=state.clock.elapsed;audio.cue(play.view.pet?4:1);}
                    else command(10);
                }
            }else if(pressed!=life::None&&pressed==play.view.spot(int(cur.x/g.scale),int(cur.y/g.scale))){
                auto rev=play.view.game.revision;
                play.click(pressed,state);
                if(pressed==life::GroundApple)audio.cue(2);
                else if(pressed==life::Bubble)audio.cue(12);
                else if(pressed==life::Pond)audio.cue(11);
                else if(rev!=play.view.game.revision||pressed==life::Canopy||pressed==life::WindowLight)audio.cue(4);
            }
            pressed=life::None;
            return 0;
        case WM_CAPTURECHANGED:case WM_CANCELMODE:
            if(pressed==life::Food)releaseFood();
            if(dragging){dragging=play.view.dragged=false;play.view.dropAt=state.clock.elapsed;state.layout=true;}
            return 0;
        case WM_RBUTTONUP:
            if(p.hit()&&play.view.spot(int(cur.x/g.scale),int(cur.y/g.scale))==life::Cat)play.popup=life::Cat;
            else showMenu=true;
            return 0;
        }
    }
    return DefWindowProcW(w,m,u,l);
}
LRESULT CALLBACK App::proc(HWND w,UINT m,WPARAM u,LPARAM l){
    if(m==WM_NCCREATE){
        auto params=reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(params->lpCreateParams));
    }
    auto self=reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    if(!self){
        if(m==WM_NCHITTEST)return HTTRANSPARENT;
        return DefWindowProcW(w,m,u,l);
    }
    try{return self->message(w,m,u,l);}
    catch(...){
        self->store.log("desktop message failed");
        self->state.layout=true;self->dragging=self->play.view.dragged=false;
        return 0;
    }
}
