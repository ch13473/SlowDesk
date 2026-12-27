#pragma once
#include <algorithm>
struct Policy {
    bool interactive{}, manual{}, full{}, hidden{}, locked{}, asleep{}, displayOff{},focus{};
    int idle=15, active=30;
    void configure(const auto& s){interactive=s.interactive;idle=s.idle;active=s.active;}
    bool visible() const {return !(full||hidden||locked||asleep||displayOff||focus);}
    bool hit() const {return visible() && interactive && !manual;}
    int budget(bool eco,bool calm) const {return eco&&calm?std::min(fps(),interactive?12:8):fps();}
    int fps() const {return !visible() || manual ? 0 : (interactive ? active : idle);}
};
struct Box {int left,top,right,bottom;};
constexpr bool covers(Box w,Box m){
    return w.left<=m.left && w.top<=m.top && w.right>=m.right && w.bottom>=m.bottom;
}
constexpr int fit(int p,int low,int high,int size){
    return std::clamp(p,low,std::max(low,high-size));
}
