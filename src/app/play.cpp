#include "play.hpp"
#include "core/orchard_motion.hpp"
#include <windows.h>
#include <ctime>
#include <cmath>
namespace life {
using std::to_wstring;
std::wstring durationText(Seconds n){
    auto seconds=n%60;
    return to_wstring(n/60)+(seconds<10?L":0":L":")+to_wstring(seconds);
}
std::wstring plotText(const Game& g,int i){
    auto b=g.beds[i];
    if(!b.kind)return L"空地 · 选择种子";
    return std::wstring(crops[b.kind])+(b.left<0?L" · 点击浇水":!b.left?L" · 点击收获":L" · 还有 "+to_wstring(b.left)+L" 秒");
}
Seconds Play::utc()const{return static_cast<Seconds>(std::time(nullptr))+offset;}
Seconds Play::ticks()const{return static_cast<Seconds>(GetTickCount64()/1000)+offset;}
void Play::sky(){
    auto time=std::time_t(utc());
    std::tm tm{};
    localtime_s(&tm,&time);
    view.hour=tm.tm_hour;
    view.light=lighting>=0?lighting:light(tm.tm_hour);
    int weather=view.game.weather;
    view.rain=weather==2||(!weather&&(view.zone==3||(tm.tm_yday*11+tm.tm_hour*2)%7==3));
}
void Play::style(const Settings& settings){
    if(view.activity==Offer&&(view.form!=settings.form||view.pet!=settings.pet))view.activity=Free;
    if(view.zone!=settings.zone||view.form!=settings.form){
        view.leaves=view.appleAt=view.pickAppleAt=-40;view.appleReady=false;
        view.millBoost=view.millPhase=0;view.snowStage=0;
    }
    view.form=settings.form;view.restricted=settings.restricted;
    coordinates();
    view.zone=settings.zone;
    if(view.pet!=settings.pet){view.wash=view.nearAt=-40;view.activity=Free;view.hello=-1;view.curl=view.gait=view.turn=view.stretch=0;speed=0;}
    view.pet=settings.pet;
    view.quietView=settings.quietView;
    hover=None;
    sky();
}
void Play::start(){
    seed^=unsigned(GetTickCount64());
    lastTick=checkpoint=ticks();
    view.game=save.open(utc());
    restored=save.recovered;
    changed=view.game.revision>0;
    if(changed)flush();
    sky();
    if(save.blocked)tell(L"存档受保护 · 请查看托盘",0,8);
    else if(restored)tell(L"已恢复花园存档",0);
    else if(view.game.reading)tell(L"上次陪读已暂停 · 点书继续",0,6);
}
void Play::tell(const std::wstring& text,double t,double seconds){
    note=text;expires=t+seconds;
}
void Play::flush(){
    if(!changed||save.blocked)return;
    if(save.commit(view.game,utc())){changed=false;checkpoint=lastTick;}
}
void Play::update(const Session& session,bool force,bool menuElapsed){
    auto& g=view.game;
    const bool enabled=session.policy.fps()!=0;
    auto t=session.clock.elapsed;
    auto now=ticks();
    int dt=int(std::clamp<Seconds>(now-lastTick,0,86400));
    if(dt||force||enabled!=available){
        lastTick=now;
        sky();
        const bool active=enabled&&available&&(dt<=5||menuElapsed);
        if(!enabled){note.clear();hover=None;popup=None;}
        if(!active&&dt>5)note.clear();
        if(!save.blocked&&g.pending()&&dt){
            auto next=g;next.advance(dt,active?dt:0);
            bool done=g.drink&&!next.drink;
            bool ready=false;
            for(int i=0;i<plots;i++)if(g.beds[i].left>0&&!next.beds[i].left)ready=true;
            bool end=done||ready||(g.running&&!next.running);
            if(end||now-checkpoint>=30){
                if(save.commit(next,utc())){
                    g=next;checkpoint=now;changed=false;
                    if(active&&done)tell(L"茶歇结束 · 慢慢回来",t);
                    if(active&&ready&&session.policy.hit())tell(L"菜畦成熟了 · 点击收获",t);
                }else tell(L"保存失败 · 已暂停写入",t,6);
            }else{g=next;changed=true;}
        }
        int reminder=reminders.tick(g,dt,active&&!g.running&&!g.drink);
        if(reminder){
            constexpr const wchar_t* prompts[]={L"喝口水，歇一歇吧",L"望望窗外的远处吧",L"要不要站起来走一走？"};
            tell(prompts[reminder-1],t,7);
        }
        available=enabled;
    }
    if(!note.empty()&&t>=expires)note.clear();
    describe(session);
}
void Play::describe(const Session& session){
    auto& g=view.game;
    if(view.activity==Offer){view.label=L"把零食拖到嘴边，或轻点一下";return;}
    if(view.compact()||view.meditation||!view.timer.empty()){view.label=view.timer;return;}
    if(!note.empty()){view.label=note;return;}
    if(!session.policy.hit()){view.label.clear();return;}
    if(hover<plots)view.label=plotText(g,hover);
    else if(hover==BasketSpot)view.label=L"收获篮  ·  草莓 "+to_wstring(g.stock[2])+L"  ·  点开泡花茶";
    else if(hover==Cat)view.label=std::wstring(petNames[view.pet])+L"  ·  轻点抚摸，长按问好";
    else if(hover==Bubble)view.label=L"点破泡泡";
    else if(hover==WindowLight)view.label=view.lampOff?L"点亮窗灯":L"轻点窗灯";
    else if(hover==GroundApple&&view.appleReady)view.label=L"轻点苹果  ·  收进篮子";
    else if(hover==Canopy){
        view.label=view.externalGarden?L"轻摇树梢":gestures[view.zone];
        if(view.zone==3&&!view.externalGarden&&view.snowStage){
            constexpr const wchar_t* steps[]={L"",L"再摇一下  ·  堆上脑袋",L"再摇一下  ·  戴上帽子",L"轻摇松树  ·  重新堆雪人"};
            view.label=steps[view.snowStage];
        }
    }
    else if(hover==Pond)view.label=L"池畔小憩  ·  饮水、远眺或起身";
    else if(hover==Sky)view.label=L"日月  ·  天气与昼夜";
    else if(hover==Book)view.label=view.reading?L"一起翻一页":g.running?L"结束陪读  ·  "+durationText(g.reading):g.reading?L"继续上次陪读":L"打开书  ·  安静陪读";
    else if(hover==Cup&&!g.drink)view.label=L"来一杯茶或咖啡";
    else if(g.drink)view.label=std::wstring(drinks[g.drink])+L"  ·  "+durationText(g.breakLeft);
    else if(g.running)view.label=L"陪读中  ·  "+durationText(g.reading);
    else view.label.clear();
}
void Play::click(int spot,const Session& s){
    if(!s.policy.hit())return;
    if(spot==Book&&(view.reading||view.form==2)){
        if(view.reading||view.game.running)flip(s.clock.elapsed);
        else view.peekBook=s.clock.elapsed;
        return;
    }
    if(spot==WindowLight){view.lampOff=view.peek>=0||view.light?!view.lampOff:false;view.peek=s.clock.elapsed;return;}
    if(spot==GroundApple&&view.area(GroundApple).w){
        view.pickAppleAt=s.clock.elapsed;view.appleReady=false;
        return;
    }
    if(spot==Canopy){
        const double t=s.clock.elapsed;
        if(view.zone&&!view.externalGarden){
            if(t-view.leaves<.24)return;
            if(view.zone==3)view.snowStage=view.snowStage%3+1;
            if(view.activity==Free)decide=std::max(decide,t+3.6);
        }
        view.leaves=t;
        if(!view.zone&&!view.externalGarden&&t-view.appleAt>=bough::duration){
            view.appleAt=t;
            if(!view.pet&&view.activity==Free)decide=std::max(decide,t+2.45);
        }
        return;
    }
    if(spot==Pond)view.tapWater=s.clock.elapsed;
    if(spot<plots){
        auto b=view.game.beds[spot];
        if(!b.kind)popup=spot;
        else if(b.left==-1)action(water+spot,s);
        else if(!b.left)action(harvest+spot,s);
        else tell(plotText(view.game,spot),s.clock.elapsed);
    }else if(spot==Bubble&&view.bubblesOn){
        view.bubblesOn=false;view.burst=s.clock.elapsed;
    }else if(spot==Book)action(view.game.running?finish:book,s);
    else if(spot==BasketSpot||spot==Cup||spot==Pond||spot==Sky)popup=spot;
}
void Play::action(int id,const Session& s){
    update(s);
    auto t=s.clock.elapsed;
    if(id==1451){flip(t);return;}
    if(id==1452){view.activity=Free;view.wake=t;view.wash=-40;nap=-1;limber=t+1.4;return;}
    if(id==1450){view.wash=t;view.activity=Free;nap=limber=-1;focusX=position;decide=t+6;return;}
    if(id>=activity&&id<=activity+Offer){
        view.wash=-40;nap=limber=-1;decide=t+12;
        const auto selected=Activity(id-activity);
        const int k=view.pet;
        std::wstring reply;
        if(selected==Boat){view.boat=t;reply=L"小船出发了";}
        else if(selected==Bubbles){view.bubbles=t;view.burst=-40;reply=L"吹泡泡 · 点一下发亮的泡泡";}
        else{
            view.hello=-1;view.since=t;view.activity=selected;view.origin=position;
            switch(selected){
                case Hello:reply=std::wstring(petNames[k])+L"  ·  "+greetings[k];break;
                case Chase:
                    view.goal=position<233?278:163;
                    reply=std::wstring(petNames[k])+L" · "+toys[k];break;
                case Offer:reply=L"亲手喂食";view.missAt=-40;view.carryingFood=false;view.reach=0;break;
                case Snack:view.foodX=view.dishX();view.foodY=view.dishY();view.reach=0;reply=std::wstring(L"给")+petNames[k]+L"一份"+treats[k];break;
                case Come:reply=std::wstring(petNames[k])+L"，来这里呀";break;
                case Doze:reply=L"在软垫上打个盹 · 轻点唤醒";break;
                case Stroll:reply=L"沿小径走一个来回";break;
                default:view.bubbles=view.boat=view.burst=-40;view.bubblesOn=false;reply=L"自由活动";break;
            }
        }
        tell(reply,t,2.2);describe(s);return;
    }
    if(id>=preview&&id<=preview+3){
        lighting=id-preview-1;sky();tell(lighting<0?L"已跟随本地时间":L"昼夜预览 · 仅本次有效",t);
        return;
    }
    if(save.blocked){tell(L"存档只读 · 请检查数据目录",t);return;}
    Game g=view.game;
    bool ok=false;
    std::wstring response;
    if(id>=plant&&id<plant+6){
        int i=(id-plant)/2;
        ok=g.act((id-plant)%2?Carrot:Tomato,i);
        response=std::wstring(L"种下")+crops[g.beds[i].kind]+L" · 再点菜畦浇水";
    }else if(id>=berry&&id<berry+plots){
        ok=g.act(Strawberry,id-berry);response=L"种下草莓 · 浇水后 90 秒成熟";
    }else if(id==brew){
        ok=g.act(BerryTea);response=L"草莓花茶 · 休息 2 分钟";
    }else if(id>=mark&&id<=unmark){
        ok=id==unmark?g.act(Unmark):g.act(Bookmark,id-mark);
        response=g.favorite?L"已收藏这次陪读 · "+durationText(g.favorite):L"已取消收藏";
    }else if(id>=water&&id<water+plots){
        ok=g.act(Water,id-water);
        response=L"浇好水了 · "+to_wstring(g.beds[id-water].left)+L" 秒后收获";
    }else if(id>=harvest&&id<harvest+plots){
        int kind=g.beds[id-harvest].kind;
        ok=g.act(Collect,id-harvest);
        if(ok)response=std::wstring(crops[kind])+L" +1  ·  篮里共 "+to_wstring(g.stock[kind-1])+L" 个";
    }else if(id==tea||id==coffee){
        ok=g.act(id==tea?Tea:Coffee);
        response=id==tea?L"泡好一杯清茶 · 休息 3 分钟":L"咖啡煮好了 · 休息 5 分钟";
    }else if(id==cancel){ok=g.act(Cancel);response=L"已提前结束茶歇";}
    else if(id==book){ok=g.act(Read);response=L"一起读一会儿 · 再点书结束";}
    else if(id==finish){ok=g.act(Finish);response=L"本次陪读  "+durationText(view.game.reading);}
    else if(id>=logHabit&&id<logHabit+3){
        int i=id-logHabit;ok=g.act(Log,i);
        response=std::wstring(names[i])+L"已记录  ·  共 "+to_wstring(g.habits[i])+L" 次";
    }else if(id>=toggleHabit&&id<toggleHabit+3)ok=g.act(Toggle,id-toggleHabit);
    else if(id==disable)ok=g.act(Disable);
    else if(id>=setPeriod&&id<=setPeriod+60)ok=g.act(Period,id-setPeriod);
    else if(id>=setWeather&&id<=setWeather+3){ok=g.act(Weather,id-setWeather);response=view.zone==3&&g.weather==2?L"轻雪":skies[g.weather];}
    if(!ok){tell(g.drink?L"请先结束茶歇":g.running?L"请先结束陪读":L"状态已变化，请再看看",t);return;}
    if(!save.commit(g,utc())){tell(L"未能保存 · 本次操作未生效",t,6);return;}
    const auto before=view.game;
    view.game=g;changed=false;checkpoint=lastTick;sky();
    // Transients follow a successful commit. Loading progress never replays a reward.
    if(id>=plant&&id<plant+6)view.sow[(id-plant)/2]=t;
    if(id>=berry&&id<berry+plots)view.sow[id-berry]=t;
    if(id>=water&&id<water+plots)view.watered[id-water]=t;
    if(id>=harvest&&id<harvest+plots){
        int i=id-harvest;view.picked[i]=t;view.pickedKind[i]=before.beds[i].kind;
    }
    if(id==book){view.opened=t;view.pageDue=-1;}
    if(id>=logHabit&&id<logHabit+3)view.logged=t;
    if(id==brew||id==tea||id==coffee)view.pour=t;
    if(id==brew||id==tea||id==coffee||id==book)view.activity=Free;
    if(id>=toggleHabit&&id<setWeather)reminders={};
    if(response.empty())response=g.mask?L"已更新轻提醒":L"轻提醒已关闭";
    tell(response,t);describe(s);
}
}

bool life::Play::feed(double t,double x,double y,bool moved){
    auto& v=view;
    v.carryingFood=false;
    if(v.activity!=Offer||v.form==3)return false;
    const auto side=v.right?1:-1;
    if(moved&&std::hypot(x-v.catX-side*10,y-v.catY+35)>34.){v.missAt=t;return false;}
    if(!moved&&v.spot(int(x),int(y))!=Food)return false;
    v.foodX=moved?x:v.dishX();v.foodY=moved?y:v.dishY();
    v.since=t;v.activity=Snack;note.clear();return true;
}
bool life::Play::observe(double t,double x){
    // Only pointer events inside our own hit region. No global pointer polling.
    auto& v=view;
    v.nearAt=t;v.gaze=std::clamp(x/32.,-1.,1.);
    if(t-previousHover>.55)strokeDistance=0;
    else strokeDistance+=std::min(14.,std::abs(x-hoverX));
    previousHover=t;hoverX=x;
    if(strokeDistance<74||t-v.strokeAt<2.3||v.walking||v.asleep||v.activity!=Free||v.meditation)return false;
    strokeDistance=0;v.strokeAt=t;v.wash=-40;
    return true;
}
bool life::Play::flip(double t){
    if(view.pausedReading||t-view.pageAt<1.55||view.cover<1)return false;
    view.pageAt=t;
    seed=seed*1664525u+1013904223u;
    view.pageDue=t+15+((seed>>16)%10);
    return true;
}
void life::Play::motion(double t,double dt){
    auto& v=view;
    auto move=[dt](double a,double b,double speed){return a+std::clamp(b-a,-dt*speed,dt*speed);};
    v.look=move(v.look,t-v.nearAt<1.2?v.gaze:0,4.8);
    const bool ready=v.curl==0&&v.gait==0&&v.turn==0&&v.stretch==0;
    v.lift=move(v.lift,v.dragged&&ready?1.:0.,v.dragged?4.8:4.);
    const double target=v.dragged&&t-v.movedAt<.14?-v.pull:0.;
    // Integrate the damped swing with bounded substeps even in 8 FPS mode.
    for(double left=dt;left>0;left-=.0125){
        double h=std::min(left,.0125);
        v.swingRate+=(144*(target-v.swing)-17*v.swingRate)*h;
        v.swing=std::clamp(v.swing+v.swingRate*h,-1.,1.);
    }
    if(v.lift==0&&!v.dragged)v.swing=v.swingRate=0;
    v.idlePhase=fmod(v.idlePhase+dt*(1.+.12*sin(t*.41)+.07*cos(t*.82)),4.);
    double reach=0;
    if(v.activity==Offer&&v.carryingFood)
        reach=std::clamp(1.-std::hypot(v.foodX-v.catX,v.foodY-v.catY+35)/73.,0.,1.);
    v.reach=move(v.reach,reach,5.);
    if(v.activity==Snack&&v.biteAt<v.since&&t-v.since>=.48)v.biteAt=t;
    bool read=v.reading||v.game.running;
    if(!v.pausedReading&&read)v.studyPhase=fmod(v.studyPhase+dt*(1.+.13*sin(t*.52)),4.2);
    const bool peek=t-v.peekBook<4.2;
    v.cover=move(v.cover,read||peek?1.:0.,1.35);
    if(!read||v.pausedReading)v.pageDue=-1;
    else if(v.pageDue<0)v.pageDue=t+5.;
    else if(t>=v.pageDue)flip(t);
    if(peek&&v.cover==1&&v.pageAt<v.peekBook)flip(t);
}
void life::Play::animate(double t,bool hold){
    const double dt=std::clamp(t-lastAnimation,0.,.2);lastAnimation=t;
    const auto& g=view.game;
    const bool shelter=!view.compact()&&(view.rain||view.light==2);
    const bool busy=view.reading||g.running;
    const bool idle=view.activity==Free&&!busy&&!view.resting&&!view.meditation&&!g.drink;
    if(hold||!idle){nap=limber=-1;focusX=position;decide=t+7;}
    if(view.sleepy){focusX=position;decide=t+8;nap=limber=-1;}
    if(idle&&!hold&&t>=decide){
        auto roll=[this](unsigned n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;};
        int choice=int(roll(6));
        if(choice==recent)choice=(choice+1)%6;
        recent=choice;
        decide=t+10+roll(12);
        if(choice<2)focusX=choice?192:(view.compact()?259:287);
        else if(choice==2||view.sleepy)nap=t+7+roll(4);
        else if(choice==3)limber=t+1.25;
        else if(choice==4&&!view.pet&&!view.walking)view.wash=t;
        else {view.nearAt=t;view.gaze=roll(2)?-.84:.84;}
    }
    const double age=t-view.since;
    if(hold&&view.activity==Doze)view.activity=Free;
    constexpr double limits[]={0.,9.,2.65,8.,0.,60.,14.,0.,4.8,16.};
    if(view.activity!=Free&&age>=limits[view.activity]){view.activity=Free;view.carryingFood=false;}
    double target=view.resting||view.meditation?192:busy?(view.compact()?219:270):
        g.drink?161:(shelter&&t>6)?321:focusX;
    if(view.restricted&&!busy)target=192;
    if(view.compact()&&view.form==2&&!busy&&!g.drink&&idle)target=192;
    if(view.activity==Free&&((view.sleepy&&idle)||t-view.wake<1.9))target=position;
    if(view.activity==Chase)target=age<5.?view.goal:view.origin;
    if(view.activity==Snack||view.activity==Offer||view.activity==Hello)target=view.origin;
    if(view.activity==Come||view.activity==Doze)target=192;
    if(view.activity==Stroll)target=age<5.?312:age<10.?161:192;
    if(view.compact())target=std::clamp(target,161.,312.);
    if(view.zone==1&&!view.compact()&&!view.externalGarden){
        // Integrate velocity instead of changing the rotor's angle at the click.
        const double gustAge=t-view.leaves;
        const double goal=(g.weather==3?.094:.036)+(gustAge>=0&&gustAge<3.4?.24:0);
        view.millBoost+=(goal-view.millBoost)*(1-std::exp(-dt*(goal>view.millBoost?4.:1.35)));
        view.millPhase=std::fmod(view.millPhase+dt*view.millBoost,1.);
    }
    const double appleAge=t-view.appleAt;
    view.appleReady=appleAge>=1.85&&appleAge<4.16&&view.pickAppleAt<view.appleAt;
    double air=t-view.bubbles;
    view.bubblesOn=air>=0&&air<12&&t-view.burst>.85;
    if(view.bubblesOn){
        view.bubbleX=int(257+27*sin(air*1.29));
        view.bubbleY=int(128+23*cos(air*.97));
    }
    const auto approach=[dt](double x,double y,double rate){
        return x+std::clamp(y-x,-dt*rate,dt*rate);
    };
    const double delta=target-position;
    const bool arrived=std::abs(delta)<.01;
    const bool doze=arrived&&!hold&&t-view.wake>=1.9&&(view.activity==Doze||
        (view.activity==Free&&(view.resting||view.meditation||(!busy&&!g.drink&&((shelter&&target==321)||view.sleepy||t<nap)))));
    view.curl=approach(view.curl,doze?1.:0.,hold?4.:1.35);
    bool stretching=view.activity==Free&&arrived&&!hold&&!doze&&(t<limber||t-view.wake<1.2);
    view.stretch=approach(view.stretch,stretching?1.:0.,1.65);
    view.releasing=!stretching;
    // Separate anticipation, weight transfer, stride and settling. Travel drives foot phase.
    const bool advance=!arrived&&!hold&&view.lift==0&&view.curl==0&&view.stretch==0;
    const int sign=delta>0?1:-1;
    // Turn through a head-on pose. The tail moves behind the body before the side changes.
    if(view.gait==0){
        bool faceBook=arrived&&busy&&!hold&&view.activity==Free&&!view.right&&view.curl==0;
        bool turning=faceBook||(advance&&view.right!=(sign>0));
        view.turn=approach(view.turn,turning?1.:0.,4.);
        if(turning&&view.turn==1.)view.right=faceBook||sign>0;
    }
    const bool aligned=advance&&view.turn==0&&view.right==(sign>0);
    view.gait=approach(view.gait,aligned?1.:0.,3.4);
    if(!aligned){speed=0;}
    else if(view.gait>=.65){
        speed=approach(speed,std::min(view.activity==Chase?56.:view.pet==2?37.:44.,sqrt(284*std::abs(delta))),142.);
        const double move=std::min(std::abs(delta),dt*speed);
        position+=sign*move;view.stride=fmod(view.stride+move/30.,1.);
    }
    if(view.activity==Hello&&arrived&&view.gait==0&&view.curl==0&&view.turn==0&&view.stretch==0&&!hold){
        if(view.hello<0)view.hello=t;
        if(t-view.hello>=2.35)view.activity=Free;
    }
    motion(t,dt);
    coordinates();
}
void life::Play::coordinates(){
    double u=std::clamp((position-192)/129.,0.,1.);
    view.catX=int(std::round(position))-(view.compact()?88:0);
    view.catY=view.compact()?136:int(std::round(232-46*u*u-3*u));
    view.walking=view.gait>0;view.asleep=view.curl>=1;
}
