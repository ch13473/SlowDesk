#pragma once
#include "scene.hpp"
#include <algorithm>
#include <cmath>

// All positions in the fixed 480 x 360 garden. No independent timers or windows.
namespace season {
inline double ramp(double u){
    u=std::clamp(u,0.,1.);
    return u*u*(3-2*u);
}
inline bool attentive(const life::World& v){
    return v.form!=3&&!v.externalGarden&&v.activity==life::Free&&!v.lift&&!v.dragged&&
        !v.resting&&!v.meditation&&!v.game.running&&!v.game.drink&&!v.reading&&
        !v.curl&&!v.turn&&!v.stretch&&!v.gait;
}
inline void paint(const life::World& v,double t,auto at,auto draw){
    using namespace orchard;
    constexpr double halfTurn=3.141592653589793;
    double d=t-v.leaves;
    if(v.zone==1){
        draw(Sails,Rotor,int(v.millPhase*4*Rotor.count)%Rotor.count,107,83,v.light);
    }
    if(d<0)return;
    if(v.zone==3&&v.snowStage){
        const double pop=std::min(d/.49,1.);
        draw(SnowFigure,WinterGuest,v.snowStage-1,40,201-7*sin(halfTurn*pop),v.light);
    }
    if(d>=8)return;
    switch(v.zone){
    case 1:
        for(int j=0;j<12;j++){
            const double u=(d-.14*j)/2.64;
            if(u<0||u>1)continue;
            at(SeasonBit,97+273*u,72+29*sin(6*u+.74*j)+3*j+70*u,.92*sin(halfTurn*u));
            if(j%4==0)at(WindLine,80+240*u,78+7*j+28*u+12*sin(8*u),.71*sin(halfTurn*u));
        }
        break;
    case 2:
        // Fireflies converge on a heart, breathe in place, then disperse.
        for(int j=0;j<25;j++){
            const double a=j*2*halfTurn/25,r=1+.045*sin(4*d);
            const double f=ramp((d-.018*j)/1.66)*ramp((6.8-d)/2.46);
            double px=86+51*sin(1.9*d+a*3)+7.1*j;
            double py=122+39*cos(d+a*7)+18*sin(2*d+j);
            double x=150+r*46*std::pow(sin(a),3.);
            double y=105-r*2.82*(13*cos(a)-5*cos(2*a)-2*cos(3*a)-cos(4*a));
            at(FireLight,px+(x-px)*f-15,py+(y-py)*f-15,
                (.84+.16*sin(4*d+j))*ramp(d*2.2)*ramp(6.8-d));
        }
        break;
    case 3:
        for(int j=0;j<24;j++){
            double u=(d-.022*j)/1.31;
            if(u<0||u>1)continue;
            at(SeasonBit,25+(j*37)%103+7*sin(8*u+j),67+12*(j%5)+113*u*u,sin(halfTurn*u));
        }
        break;
    case 4:{
        for(int j=0;j<18;j++){
            double u=(d-.077*j)/2.97;
            if(u<0||u>1)continue;
            at(SeasonBit,47+(j*47)%114+107*u+18*sin(10*u+j),59+17*sin(j)+161*u,sin(halfTurn*u));
        }
        const bool onHead=attentive(v);
        double u=ramp(d/1.87),off=ramp((d-3.3)/1.67);
        double x=onHead?v.catX+(v.right?-6:6):198;
        double y=onHead?v.catY-(v.pet==2?65:v.pet?59:62):160;
        draw(Blossom,Sakura,0,113+(x-113)*u+13*sin(4*halfTurn*u)+71*off,
            75+(y-75)*u+5*sin(halfTurn*u)+(-18+76*off)*off,v.light,ramp(d*4)*ramp(5-d));
        break;
    }
    case 5:{
        for(int j=0;j<14;j++){
            double u=(d-.068*j)/2.34;
            if(u<0||u>1)continue;
            at(SeasonBit,52+6*j+23*sin(9*u+j)-28*u,66+22*cos(j)+153*u,sin(halfTurn*u));
        }
        const double emerge=ramp((d-.67)/1.34),leave=ramp((d-4.78)/1.76);
        double sniff=.5+.5*sin(6*d);
        draw(Quills,Hedge,int(11*sniff),51+38*emerge-38*leave,
            226+5*emerge+2*sin(d*11)*(1-emerge+leave),v.light,emerge*(1-leave),leave<.01);
        break;
    }
    }
}
}
