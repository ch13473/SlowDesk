#include "desktop.hpp"
#include "app/play.hpp"
namespace {
using namespace life;
void item(HMENU h,int id,const std::wstring& name,bool checked=false){
    AppendMenuW(h,MF_STRING|(id?0:MF_GRAYED)|(checked?MF_CHECKED:0),id,name.c_str());
}
void divide(HMENU h){AppendMenuW(h,MF_SEPARATOR,0,nullptr);}
HMENU nest(HMENU parent,const std::wstring& title){
    HMENU menu=CreatePopupMenu();
    if(!menu||!AppendMenuW(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),title.c_str())){
        if(menu)DestroyMenu(menu);
        throw E_FAIL;
    }
    return menu;
}
void fill(HMENU h,const World& v,int spot,bool direct=false){
    const auto& g=v.game;
    if(spot==Cat){
        auto k=v.pet;
        item(h,0,std::wstring(animals[k])+L" · "+petNames[k]);
        divide(h);
        item(h,activity+Hello,std::wstring(greetings[k])+L"   ·   长按伙伴");
        item(h,activity+Chase,toys[k]);
        if(direct)item(h,activity+Offer,L"亲手喂食  ·  拖动或轻点零食");
        item(h,activity+Snack,std::wstring(L"分享")+treats[k]);
        item(h,activity+Come,L"叫到身边");
        if(!k)item(h,1450,L"洗洗脸");
        item(h,1452,L"伸个懒腰");
        if(v.reading||v.game.running)item(h,v.pausedReading?0:1451,L"一起翻一页");
        if(!v.compact()&&!v.quietView&&!v.meditation)item(h,activity+Bubbles,L"吹泡泡   ·   点击戳破");
        item(h,activity+Doze,v.form==1?L"原地小睡":L"铺垫小睡",v.activity==Doze);
        item(h,activity+Stroll,L"一起散步");
        if(!v.compact())item(h,activity+Boat,L"池塘放纸船");
        divide(h);item(h,activity,L"结束互动，恢复自由活动");
        return;
    }
    using std::to_wstring;
    if(spot<plots){
        auto b=g.beds[spot];
        item(h,0,L"第 "+to_wstring(spot+1)+L" 畦   ·   "+plotText(g,spot));
        divide(h);
        if(!b.kind){
            item(h,plant+spot*2,L"种番茄     30 秒");
            item(h,plant+spot*2+1,L"种胡萝卜   60 秒");
            item(h,berry+spot,L"种草莓     90 秒");
        }else if(b.left<0)item(h,water+spot,L"浇水");
        else if(!b.left)item(h,harvest+spot,L"收获");
        else item(h,0,L"已经浇过水，离线也会生长");
    }else if(spot==BasketSpot){
        item(h,0,L"收获篮   ·   番茄 "+to_wstring(g.stock[0])+L"   胡萝卜 "+to_wstring(g.stock[1])+L"   草莓 "+to_wstring(g.stock[2]));
        item(h,g.stock[2]&&!g.running&&!g.drink?brew:0,L"泡草莓花茶   ·   用 1 颗草莓，2 分钟");
    }else if(spot==Cup){
        item(h,0,L"茶桌   ·   已完成 "+to_wstring(g.cups)+L" 次茶歇");
        divide(h);
        if(g.drink){
            item(h,0,std::wstring(drinks[g.drink])+L"   "+durationText(g.breakLeft));
            item(h,cancel,L"提前结束");
        }else if(g.running)item(h,0,L"陪读中，请先结束陪读");
        else{item(h,tea,L"泡一杯清茶    3 分钟");item(h,coffee,L"煮一杯咖啡    5 分钟");
            item(h,g.stock[2]?brew:0,L"草莓花茶   ·   用 1 颗草莓，2 分钟");}
    }else if(spot==Book){
        item(h,0,L"累计陪读  "+durationText(g.total)+L"  （分:秒）");
        if(g.drink)item(h,0,L"请先结束茶歇");
        else if(!g.running)item(h,book,g.reading?L"继续上次陪读":L"开始陪读");
        if(g.running||g.reading)item(h,finish,L"结束并记录  "+durationText(g.reading));
        divide(h);
        item(h,0,g.history[0]?L"最近的记录 · 从新到旧":L"还没有完成的陪读");
        for(int i=0;i<5&&g.history[i];i++)item(h,mark+i,to_wstring(i+1)+L"     "+durationText(g.history[i])+L"    收藏此时长");
        if(g.favorite)item(h,unmark,L"已收藏  "+durationText(g.favorite)+L"   ·   取消收藏");
    }else if(spot==Pond){
        item(h,activity+Boat,L"放一只纸船");divide(h);item(h,0,L"记录一次");
        for(int i=0;i<3;i++)item(h,logHabit+i,std::wstring(names[i])+L"   ·   已记录 "+to_wstring(g.habits[i])+L" 次");
        divide(h);item(h,0,L"轻提醒 · 仅在花园中显示");
        for(int i=0;i<3;i++)item(h,toggleHabit+i,std::wstring(names[i])+L"提醒",g.mask&(1<<i));
        auto m=nest(h,L"轮换间隔  "+to_wstring(g.minutes)+L" 分钟");
        for(int n:{1,10,20,30,45,60})item(m,setPeriod+n,to_wstring(n)+(n==1?L" 分钟 · 体验":L" 分钟"),g.minutes==n);
        item(h,disable,L"关闭全部提醒",!g.mask);
    }else if(spot==Sky){
        for(int i=0;i<4;i++)item(h,setWeather+i,i==2&&v.zone==3?L"轻雪":skies[i],g.weather==i);
        divide(h);
        int id=preview;
        for(auto s:{L"跟随本地时间",L"预览白天",L"预览黄昏",L"预览夜晚"})item(h,id++,s);
    }
}
}
void gardenMenus(HMENU root,const life::Play& play){
    const auto& g=play.view.game;
    if(play.save.blocked)item(root,0,L"花园存档只读 · 写入已停止");
    else if(play.save.degraded)item(root,0,L"主存档已保存 · 镜像未更新");
    else if(play.restored)item(root,0,L"已从有效副本恢复花园");
    const auto& v=play.view;
    auto zone=nest(root,std::wstring(L"更换风景  ·  ")+zoneNames[v.zone]);
    for(int i=0;i<6;++i)item(zone,400+i,zoneNames[i],v.zone==i);
    divide(zone);
    item(zone,420,L"清静模式  ·  收起菜畦、茶桌和书",v.quietView);
    auto pet=nest(root,std::wstring(L"选择伙伴  ·  ")+petNames[v.pet]);
    for(int i=0;i<4;++i)item(pet,410+i,std::wstring(animals[i])+L"  ·  "+petNames[i],v.pet==i);
    fill(nest(root,L"陪伙伴玩"),v,Cat);
    divide(root);
    auto farm=nest(root,L"菜园与收获篮");
    fill(farm,v,BasketSpot);
    divide(farm);
    for(int i=0;i<plots;i++)fill(nest(farm,std::to_wstring(i+1)+L"   "+plotText(g,i)),v,i);
    fill(nest(root,L"茶桌与咖啡"),v,Cup);
    fill(nest(root,L"陪读与记录"),v,Book);
    fill(nest(root,L"池畔小憩与提醒"),v,Pond);
    fill(nest(root,L"天气与昼夜"),v,Sky);
}
int objectMenu(HWND w,const life::Play& play,int spot){
    HMENU h=CreatePopupMenu();
    if(!h)return 0;
    struct Owner{HMENU h;~Owner(){DestroyMenu(h);}} owner{h};
    fill(h,play.view,spot,true);
    POINT pt{};GetCursorPos(&pt);SetForegroundWindow(w);
    int id=TrackPopupMenu(h,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,pt.x,pt.y,0,w,nullptr);
    PostMessageW(w,WM_NULL,0,0);
    return id;
}
