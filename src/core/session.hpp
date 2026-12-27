#pragma once
#include "model.hpp"
struct Session {
    Settings settings;
    Policy policy;
    Clock clock;
    double lastPet=-10;
    bool wantGpu{},quit{},layout=true,rebuild{},reload{},dirty{};
    int pets{},resets{};
    void load(Settings s){settings=s;policy.configure(s);policy.hidden=s.invisible;}
    void command(int id){
        auto before=settings;
        switch(id){
        case 1:
            settings.interactive=!settings.interactive;
            break;
        case 2:policy.manual=!policy.manual;break;
        case 3:policy.hidden=!policy.hidden;settings.invisible=false;break;
        case 4:case 5:wantGpu=id==5;layout=true;break;
        case 6:settings.corner=4;settings.monitor=0;layout=true;break;
        case 7:quit=true;return;
        case 8:
            settings={};policy.hidden=policy.manual=policy.focus=false;
            wantGpu=false;layout=true;break;
        case 9:++resets;layout=rebuild=true;break;
        case 10:if(policy.hit()){lastPet=clock.elapsed;++pets;}return;
        case 35:settings.eco=!settings.eco;break;
        case 11:policy.focus=!policy.focus;break;
        case 12:layout=reload=true;break;
        case 13:settings.invisible=policy.hidden=policy.focus=false;break;
        case 430:case 431:case 432:case 433:
            settings.form=id-430;settings.invisible=policy.hidden=policy.focus=false;
            settings.immersive=false;layout=true;break;
        case 434:policy.hidden=settings.invisible=true;break;
        case 435:settings.restricted=!settings.restricted;break;
        case 436:settings.sense=!settings.sense;break;
        case 437:settings.keepAudio=!settings.keepAudio;break;
        case 438:settings.immersive=!settings.immersive;layout=true;break;
        default:
            if(id>=400&&id<406)settings.zone=id-400;
            else if(id>=410&&id<414)settings.pet=id-410;
            else if(id==420)settings.quietView=!settings.quietView;
            else if(id<0){settings.monitor=-id;layout=true;}
            else if(id>=20&&id<=23){settings.corner=id-19;layout=true;}
            else if(id>=30&&id<=32)settings.idle=idleRates[id-30];
            else if(id>=33&&id<=34)settings.active=activeRates[id-33];
            else for(int z:zooms)if(id==z){settings.zoom=z;layout=true;break;}
        }
        policy.configure(settings);
        if(settings!=before)dirty=true;
    }
};
