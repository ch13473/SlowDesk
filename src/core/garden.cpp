#include "garden.hpp"
namespace life {
bool Game::act(Action a,int arg){
    if(a<=Collect){
        if(arg<0||arg>=plots)return false;
        auto& b=beds[arg];
        if(a==Tomato||a==Carrot||a==Strawberry){
            if(b.kind)return false;
            b={a==Tomato?1:a==Carrot?2:3,-1};
        }else if(a==Water){
            if(!b.kind||b.left!=-1)return false;
            b.left=duration(b.kind);
        }else{
            if(!b.kind||b.left!=0||stock[b.kind-1]>=1000000000)return false;
            ++stock[b.kind-1];b={};
        }
        return true;
    }
    switch(a){
    case Bookmark:
        if(arg<0||arg>=5||!history[arg])return false;
        favorite=history[arg];return true;
    case Unmark:favorite=0;return true;
    case BerryTea:
        if(drink||running||!stock[2])return false;
        --stock[2];drink=3;breakLeft=120;return true;
    case Tea:case Coffee:
        if(drink||running)return false;
        drink=a==Tea?1:2;breakLeft=drink==1?180:300;return true;
    case Cancel:
        if(!drink)return false;
        drink=breakLeft=0;return true;
    case Read:
        if(drink||running)return false;
        running=true;return true;
    case Finish:
        if(!running&&!reading)return false;
        if(reading){
            total+=reading;
            for(int i=4;i>0;--i)history[i]=history[i-1];
            history[0]=reading;
        }
        reading=0;running=false;return true;
    case Log:
        if(!index(arg)||habits[arg]>=1000000000)return false;
        ++habits[arg];return true;
    case Toggle:
        if(arg<0||arg>=plots)return false;
        mask^=1<<arg;return true;
    case Disable:mask=0;return true;
    case Period:
        if(!period(arg))return false;
        minutes=arg;return true;
    case Weather:
        if(arg<0||arg>3)return false;
        weather=arg;return true;
    default:return false;
    }
}
bool Game::pending()const{
    for(auto b:beds)if(b.left>0)return true;
    return drink||running;
}
void Game::advance(int seconds,int active){
    seconds=std::clamp(seconds,0,86400);
    for(auto& b:beds)if(b.left>0)b.left=std::max(0,b.left-seconds);
    if(drink){
        breakLeft=std::max(0,breakLeft-seconds);
        if(!breakLeft){drink=0;cups=std::min(1000000000,cups+1);}
    }
    if(running){
        reading=std::min(86400,reading+std::clamp(active,0,seconds));
        if(reading==86400)act(Finish);
    }
}
int Game::offline(Seconds utc){
    running=false;
    int dt=stamp&&utc>stamp?int(std::min<Seconds>(86400,utc-stamp)):0;
    advance(dt,0);stamp=std::max(utc,stamp);
    return dt;
}
int Reminders::tick(const Game& g,int dt,bool available){
    if(!available||!g.mask){elapsed=0;return 0;}
    elapsed+=std::clamp(dt,0,86400);
    if(elapsed<g.minutes*60)return 0;
    elapsed=0;
    for(int i=0;i<3;++i){
        auto item=next;next=(next+1)%3;
        if(g.mask&(1<<item))return item+1;
    }
    return 0;
}
}
