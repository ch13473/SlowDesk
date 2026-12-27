#include "core/session.hpp"
#include "storage/store.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <chrono>
#include <windows.h>
#define CHECK(test) do { if(!(test)){std::printf("%s:%d: %s\n",__FILE__,__LINE__,#test);return 1;} }while(false)
namespace fs=std::filesystem;
int policy(){
    Settings s;
    Policy p;
    p.interactive=true;
    for(int flags=0;flags<128;flags++){
        p.hidden=flags&1;p.full=flags&2;p.locked=flags&4;p.asleep=flags&8;
        p.displayOff=flags&16;p.manual=flags&32;p.focus=flags&64;
        CHECK(p.visible()==((flags&95)==0));
        CHECK(p.hit()==(flags==0));
        CHECK(p.fps()==(flags?0:30));
    }
    p={};s.idle=8;s.active=24;
    p.configure(s);
    CHECK(p.fps()==8);
    p.interactive=true;CHECK(p.fps()==24);
    CHECK(p.budget(false,true)==24&&p.budget(true,true)==12);
    p.interactive=false;CHECK(p.budget(true,true)==8);
    p.manual=true;CHECK(p.budget(true,true)==0);
    Clock c;
    c.resume(2); c.tick(2.1,15);
    CHECK(c.elapsed>.09 && c.elapsed<.11);
    c.resume(150);c.tick(150,15);
    CHECK(c.elapsed<.11 && c.next>150);
    c.tick(180,15);CHECK(c.elapsed<=.31 && c.next>180);
    return 0;
}
int commands(){
    Session s;
    s.command(2);s.command(11);s.command(1);
    CHECK(!s.policy.visible()&&s.policy.manual&&s.policy.interactive);
    s.command(11);CHECK(s.policy.visible()&&!s.policy.hit());
    s.command(2);CHECK(s.policy.hit());
    s.command(35);CHECK(s.settings.eco);
    s.command(431);CHECK(s.settings.form==1&&s.settings.compactMode());
    s.command(434);CHECK(!s.policy.visible()&&s.settings.invisible);
    s.command(13);CHECK(s.policy.visible()&&!s.settings.invisible);
    s.command(432);s.command(435);CHECK(s.settings.restricted);
    s.command(430);CHECK(!s.settings.compactMode());
    s.command(30);s.command(33);CHECK(s.policy.fps()==24);
    s.command(1);CHECK(s.policy.fps()==8);
    s.command(5);s.command(200);s.command(20);s.command(-8);
    CHECK(s.wantGpu&&s.settings.zoom==200&&s.settings.corner==1&&s.settings.monitor==8);
    s.policy.locked=true;s.command(8);
    CHECK(s.settings==Settings{}&&!s.wantGpu&&!s.policy.visible());
    s.command(13);CHECK(!s.policy.visible());
    s.policy.locked=false;s.command(10);CHECK(!s.pets);
    s.command(1);s.command(10);CHECK(s.pets==1);
    return 0;
}
int layout(){
    Settings s;
    for(int dpi:{96,120,144,192,288,384}){
        for(int z:zooms){
            for(int corner=0;corner<=4;++corner){
                for(Box b: {Box{-1920,-80,0,880},Box{0,0,320,240},Box{0,52,1920,1080}}){
                    s.zoom=z;s.corner=corner;s.x=8750;s.y=10000;
                    auto g=place(s,b,dpi);
                    CHECK(g.x>=b.left && g.y>=b.top);
                    CHECK(g.x+g.w<=b.right && g.y+g.h<=b.bottom);
                    CHECK(g.w>0 && g.h>0 && g.scale<=4);
                    auto old=g;
                    remember(s,b,g,g.x,g.y);
                    CHECK(s.corner==0);
                    g=place(s,b,dpi);
                    CHECK(abs(old.x-g.x)<=1 && abs(old.y-g.y)<=1);
                }
            }
        }
    }
    auto g=place(Settings{}, {0,0,2560,1400},96);
    CHECK(g.x==2070 && g.y==1037 && g.w==480 && g.h==360);
    return 0;
}
int codec(){
    Settings s;
    s.monitor=23;s.zoom=125;s.interactive=true;s.idle=12;s.active=24;
    auto bytes=serialize(s);
    Settings loaded;
    CHECK(parse(bytes,loaded)==Status::ok && s==loaded);
    for(size_t i=0;i<bytes.size();++i){
        CHECK(parse(bytes.substr(0,i),loaded)!=Status::ok);
        auto damaged=bytes;damaged[i]^=1;
        CHECK(parse(damaged,loaded)!=Status::ok);
    }
    CHECK(parse("SlowDesk 5\nfuture",loaded)==Status::newer);
    for(int zone=0;zone<6;zone++)for(int pet=0;pet<4;pet++){
        s.form=pet;s.sense=zone%2;s.invisible=pet==1;s.keepAudio=zone==3;
        s.eco=zone%2;s.pet=pet;s.zone=zone;s.quietView=pet==1;
        CHECK(parse(serialize(s),loaded)==Status::ok&&loaded==s);
    }
    s.zone=-1;CHECK(!valid(s));s.zone=0;s.pet=4;CHECK(!valid(s));s.pet=0;
    CHECK(parse(bytes+"x",loaded)!=Status::ok);
    s.zoom=0;CHECK(!valid(s));s.zoom=100;s.idle=1000;CHECK(!valid(s));
    s.idle=15;s.x=-1;CHECK(!valid(s));
    return 0;
}
int storage(){
    const auto dir=fs::temp_directory_path()/("SlowDesk-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    struct Cleanup{fs::path p;~Cleanup(){std::error_code ec;fs::remove_all(p,ec);}} cleanup{dir};
    auto primary=dir/"settings.dat",backup=dir/"settings.bak";
    Store store(dir);
    CHECK(store.load()==Settings{});
    Settings a;a.zoom=125;
    CHECK(store.save(a));
    Settings b=a;b.zoom=150;
    CHECK(store.save(b));
    CHECK(Store(dir).load()==b);
    std::ofstream(primary)<<"truncated";
    Store recovery(dir);
    CHECK(recovery.load()==a && recovery.recovered);
    CHECK(Store(dir).load()==a);
    CHECK(fs::exists(backup));
    std::ofstream(primary)<<"SlowDesk 9\nunknown";
    Store future(dir);
    CHECK(future.load()==Settings{} && future.readOnly);
    CHECK(!future.save(b));
    CHECK(fs::file_size(primary)==19);
    std::ofstream(primary,std::ios::binary)<<serialize(b);
    Store locked(dir);
    CHECK(locked.load()==b);
    std::ofstream(primary,std::ios::binary)<<serialize(a);
    CHECK(!locked.save(Settings{}));
    CHECK(Store(dir).load()==a);
    std::ofstream(primary)<<"bad";std::ofstream(backup)<<"bad";
    Store broken(dir);CHECK(broken.load()==Settings{});
    CHECK(broken.save(b));CHECK(Store(dir).load()==b);
    HANDLE hold=CreateFileW(primary.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(hold!=INVALID_HANDLE_VALUE);
    CHECK(!broken.save(a)&&broken.readOnly);
    CloseHandle(hold);
    CHECK(Store(dir).load()==b);
    for(auto& item:fs::directory_iterator(dir))CHECK(item.path().string().find(".tmp.")==std::string::npos);
    std::ofstream(dir/"events.log")<<std::string(65536,'x');
    broken.begin();CHECK(fs::exists(dir/"events.old"));
    Store restart(dir);restart.load();restart.begin();CHECK(restart.interrupted);
    restart.finish();CHECK(!fs::exists(dir/"running.flag"));
    fs::create_directory(dir/"invalid");std::ofstream(dir/"invalid/settings.dat")<<std::string(8192,'x');
    Store oversized(dir/"invalid");CHECK(oversized.load()==Settings{} && oversized.readOnly);
    return 0;
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view key=argv[1];
    if(key=="policy")return policy();
    if(key=="commands")return commands();
    if(key=="layout")return layout();
    if(key=="codec")return codec();
    if(key=="storage")return storage();
    return 2;
}
