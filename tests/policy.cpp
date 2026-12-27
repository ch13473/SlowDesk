#include "core/model.hpp"
#include <cstdio>
#define CHECK(e) do { if (!(e)) { std::printf("FAILED %d\n",__LINE__); return 1; } } while(0)
int main(){
    Policy p{};
    CHECK(p.visible() && p.fps()==15 && !p.hit());
    p.interactive=true;
    CHECK(p.hit() && p.fps()==30);
    p.manual=true;
    CHECK(!p.fps() && !p.hit() && p.visible());
    p.locked=p.full=true;
    CHECK(!p.visible() && !p.fps());
    p.locked=false;
    CHECK(!p.visible());
    p.full=false;
    CHECK(!p.fps() && p.visible());
    p.manual=false;
    p.asleep=true;
    CHECK(!p.visible());
    p.asleep=false;
    p.hidden=true;
    CHECK(!p.fps() && !p.visible());
    p.hidden=false;
    CHECK(p.hit());
    CHECK(covers({-1920,0,0,1080},{-1920,0,0,1080}));
    CHECK(!covers({0,0,1920,1040},{0,0,1920,1080}));
    CHECK(!covers({0,0,1920,1080},{-1920,0,0,1080}));
    CHECK(fit(-10,-1920,0,480)==-480);
    CHECK(fit(45,0,300,480)==0);
    CHECK(fit(-2300,-1920,0,480)==-1920);
    return 0;
}
