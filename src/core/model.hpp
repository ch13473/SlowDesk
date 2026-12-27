#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <cmath>

inline constexpr int zooms[]{60,80,100,125,150,200};
inline constexpr int idleRates[]{8,12,15}, activeRates[]{24,30};
struct Settings {
    int monitor{}, zoom=100, corner=4, x=10000, y=10000;
    bool interactive{};
    int idle=15,active=30;
    int zone{},pet{};
    bool quietView{},eco{};
    int form{};
    bool restricted{},sense{},keepAudio{},invisible{},immersive{};
    bool compactMode()const{return form==1||form==2;}
    bool operator==(const Settings&) const = default;
};
#include "policy.hpp"
struct Geometry {
    int x{},y{},w{},h{};
    double scale=1;
    int px(double n) const{return int(std::round(n*scale));}
};
Geometry place(const Settings&,Box,int dpi);
void remember(Settings&,Box,Geometry,int x,int y);
enum class Status {ok,invalid,newer};
bool valid(const Settings&);
std::string serialize(const Settings&);
Status parse(std::string_view,Settings&);

struct Clock {
    double elapsed{},last{},next{};
    void resume(double t){last=next=t;}
    void tick(double t,int fps){
        if(fps<=0)return;
        elapsed+=std::clamp(t-last,0.,.2);
        last=t;
        next+=1./fps;
        if(next<=t)next=t+1./fps;
    }
};
