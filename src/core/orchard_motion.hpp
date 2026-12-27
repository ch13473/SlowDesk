#pragma once
#include <algorithm>
#include <cmath>
namespace bough {
inline constexpr double duration=5.6;
struct FruitPose {double x,y,angle,opacity,shadow;};
inline double smooth(double u){
    u=std::clamp(u,0.,1.);
    return u*u*(3.-2.*u);
}
// Seconds on the scene clock. No wall time, particles, timers or save mutations.
inline FruitPose fruit(double age,double breeze){
    constexpr double release=.36,impact=.94,ground=233.;
    if(age<0||age>=duration)return {151+breeze,111+.35*breeze,.11*breeze,1,0};
    if(age<release){
        double shake=sin(age*26)*sin(age*3.14159265/release);
        return {151+4*shake+breeze,111+.35*breeze,.56*shake+.11*breeze,1,0};
    }
    if(age>=4.8)return {151+breeze,111+.35*breeze,.11*breeze,smooth((age-4.8)/.8),0};
    double u=std::min(1.,(age-release)/(impact-release));
    double x=151+breeze*(1-u)-9*u, y=111+.35*breeze*(1-u)+(ground-111)*u*u;
    double angle=-.88*u+.11*breeze*(1-u);
    if(age>=impact){
        // Rebound height is proportional to flight time squared.
        double t=age-impact;
        auto arc=[](double s){return s>0&&s<1?4*s*(1-s):0.;};
        y-=16*arc(t/.42)+3.65*arc((t-.42)/.2);
        x-=28*(1-std::pow(1-std::min(t/.94,1.),2));
        angle+=1.46*smooth(t/.62)+.26*std::sin(19*t)*std::exp(-4*t);
    }
    double alpha=smooth((4.8-age)/.63);
    return {x,y,angle,alpha,alpha*smooth((y-182)/51.)};
}
}
