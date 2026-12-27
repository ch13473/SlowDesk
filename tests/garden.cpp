#include "storage/save.hpp"
#include <windows.h>
#include <chrono>
#include <fstream>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
using namespace life;
int crops(){
    Game g;
    CHECK(!g.act(Water,0)&&!g.act(Collect,1)&&!g.act(Tomato,4));
    CHECK(!g.act(BerryTea)&&!g.act(Log,3)&&g.act(Strawberry,3)&&g.act(Water,3));
    CHECK(g.beds[3].left==90);
    g.advance(89,0);CHECK(!g.act(Collect,3));
    g.advance(1,0);CHECK(g.act(Collect,3)&&!g.act(Collect,3)&&g.stock[2]==1);
    CHECK(g.act(Read)&&!g.act(BerryTea)&&g.stock[2]==1&&g.act(Finish));
    CHECK(g.act(BerryTea)&&g.stock[2]==0&&g.breakLeft==120&&!g.act(BerryTea));
    g.advance(120,0);CHECK(g.cups==1&&!g.drink&&!g.act(BerryTea));
    CHECK(g.act(Tomato,0)&&g.act(Carrot,1));
    g.advance(80000,0);
    CHECK(g.beds[0].left==-1&&!g.act(Collect,0));
    CHECK(g.act(Water,0)&&g.act(Water,1)&&!g.act(Water,1));
    g.advance(29,0);
    CHECK(g.beds[0].left==1&&!g.act(Collect,0));
    g.advance(1,1);
    CHECK(g.act(Collect,0)&&!g.act(Collect,0)&&g.stock[0]==1);
    CHECK(g.beds[1].left==30);
    CHECK(!g.act(Carrot,1)&&g.act(Carrot,0));
    g.stamp=2000;
    CHECK(g.offline(1500)==0&&g.stamp==2000);
    CHECK(g.offline(2010)==10&&g.beds[1].left==20);
    CHECK(g.offline(2010)==0);
    CHECK(g.offline(9999999999LL)==86400&&g.beds[1].left==0);
    CHECK(g.beds[0].left==-1&&g.stock[1]==0);
    CHECK(g.act(Collect,1)&&!g.act(Collect,1)&&g.stock[1]==1);
    return 0;
}
int rituals(){
    Game g;
    CHECK(g.act(Tea)&&!g.act(Coffee)&&!g.act(Read));
    g.advance(179,0);
    CHECK(g.breakLeft==1&&g.cups==0);
    g.advance(1,0);CHECK(!g.drink&&g.cups==1);
    CHECK(g.act(Coffee)&&g.act(Cancel)&&g.cups==1);
    CHECK(g.act(Read));g.advance(100,30);
    CHECK(g.reading==30);
    g.stamp=400;g.offline(600);
    CHECK(g.reading==30&&!g.running);
    CHECK(g.act(Read)&&g.running);
    g.advance(10,10);
    CHECK(g.act(Finish)&&!g.act(Finish)&&g.total==40&&g.history[0]==40);
    for(int i=1;i<=15;i++){CHECK(g.act(Read));g.advance(i,i);CHECK(g.act(Finish));}
    CHECK(g.history[0]==15&&g.history[4]==11&&g.total==160);
    CHECK(g.act(Bookmark,2)&&g.favorite==13&&g.act(Weather,3)&&!g.act(Weather,4));
    CHECK(!g.act(Bookmark,5)&&g.favorite==13);
    g.revision=3;g.stamp=100;Game back;
    CHECK(decode(encode(g),back)==Status::ok&&back.favorite==13&&back.weather==3);
    CHECK(g.act(Unmark)&&g.favorite==0);
    Reminders r;
    CHECK(!r.tick(g,10000,true));
    CHECK(g.act(Toggle,0)&&g.act(Toggle,2)&&g.act(Period,1));
    CHECK(!r.tick(g,59,true)&&!r.tick(g,900,false));
    CHECK(!r.tick(g,59,true)&&r.tick(g,1,true)==1);
    CHECK(r.tick(g,3600,true)==3&&!r.tick(g,1,true));
    CHECK(g.act(Disable)&&!r.tick(g,999,true));
    CHECK(g.act(Log,1)&&g.habits[1]==1);
    CHECK(light(5)==2&&light(6)==0&&light(17)==1&&light(20)==2);
    return 0;
}
int storage(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("slowdesk-life-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    struct Cleanup{fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{dir};
    auto main=dir/"garden.dat",bak=dir/"garden.bak";
    Save a(dir);auto g=a.open(100);
    CHECK(!a.blocked&&g.act(Tomato,0)&&g.act(Water,0));
    CHECK(a.commit(g,100));auto seed=encode(g);
    CHECK(g.act(Read));g.advance(10,10);CHECK(a.commit(g,110));
    Save b(dir);auto next=b.open(140);
    CHECK(next.beds[0].left==0&&next.reading==10&&!next.running);
    CHECK(next.act(Collect,0)&&b.commit(next,140));
    std::ofstream(main)<<"corrupt";
    Save c(dir);auto recovered=c.open(145);
    CHECK(c.recovered&&recovered.stock[0]==1&&!recovered.act(Collect,0));
    CHECK(c.commit(recovered,145));
    std::ofstream(bak,std::ios::binary)<<seed;
    Save d(dir);auto latest=d.open(150);CHECK(latest.stock[0]==1);
    CHECK(d.commit(latest,150));
    auto bytes=encode(latest);
    Game decoded;
    CHECK(decode(bytes,decoded)==Status::ok);
    for(size_t i=0;i<bytes.size();i++){
        auto copy=bytes;copy[i]^=1;
        CHECK(decode(copy,decoded)!=Status::ok&&decode(bytes.substr(0,i),decoded)!=Status::ok);
    }
    auto hold=CreateFileW(main.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(hold!=INVALID_HANDLE_VALUE);
    CHECK(latest.act(Carrot,2)&&!d.commit(latest,155));
    CloseHandle(hold);
    CHECK(!Save(dir).open(155).beds[2].kind);
    Save mirror(dir);auto clean=mirror.open(155);
    auto prev=clean;
    auto holdBackup=CreateFileW(bak.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(holdBackup!=INVALID_HANDLE_VALUE);
    CHECK(clean.act(Log,2)&&mirror.commit(clean,156)&&mirror.degraded);
    CloseHandle(holdBackup);
    Save fresh(dir);auto restored=fresh.open(157);
    CHECK(fresh.recovered&&restored.habits[2]==1&&restored.stock[0]==1);
    CHECK(fresh.commit(restored,157));
    CHECK(!fresh.commit(prev,158));
    CHECK(Save(dir).open(158).habits[2]==1);
    Save e(dir);e.open(155);std::ofstream(main)<<"SlowDeskGarden 3\nfuture";
    CHECK(!e.commit(latest,160));
    Save f(dir);f.open(160);CHECK(f.blocked&&!f.commit(latest,160));
    std::ofstream(main)<<"bad";std::ofstream(bak)<<"bad";
    Save bad(dir);bad.open(161);CHECK(bad.blocked);
    return 0;
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string key=argv[1];
    return key=="crops"?crops():key=="rituals"?rituals():storage();
}
