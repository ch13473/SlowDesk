#include "scene.hpp"
#include "orchard_motion.hpp"
#include "season_motion.hpp"
#include <cmath>
#include <algorithm>
namespace {
constexpr double pi=3.141592653589793;
double unit(double t){return std::clamp(t,0.,1.);}
double ease(double t){t=unit(t);return t*t*(3-2*t);}
int key(orchard::Clip clip,double f){return int(round((clip.count-1)*unit(f)));}
}
void Scene::update(double t,double pet){
    using namespace orchard;
    blendLight(t);
    poses.clear();
    auto at=[&](Part p,double x,double y,double a=1.){
        // A soft exclusion around the eyes also covers airborne weather particles.
        if(p==SeasonBit&&world.form!=3){
            const double dx=x+8-world.catX,dy=y+8-(world.catY-44+21*world.curl-13*world.lift);
            a*=ease((dx*dx+dy*dy-520)/680);
        }
        if(a>.002)poses.push_back({p,int(round(x*scale)),int(round(y*scale)),float(unit(a))});
    };
    auto draw=[&](Part p,Clip c,int n,double x,double y,int light=0,double alpha=1.,bool rev=false){
        atlas.load(sprites[p],c,n,scale,rev,light);at(p,x-c.x,y-c.y,alpha);
    };
    const auto& v=world;const auto& g=v.game;
    const int light=v.light;
    const bool night=light==2;
    const double x=v.catX,y=v.catY,age=t-v.since;
    const bool garden=!v.quietView&&v.form!=3&&!v.meditation;
    const double pageTime=t-v.pageAt;
    const bool turningPage=v.cover>=1&&pageTime>=0&&pageTime<1.32;
    const int page=turningPage?key(Desk,pageTime/1.32):key(Cover,v.cover);
    const Clip book=turningPage?Desk:Cover;
    const bool orchardView=!compact&&!v.zone&&!customGround;
    const double appleAge=t-v.appleAt;
    if(orchardView){
        const bool windy=g.weather==3;
        const double gust=std::max(0.,t-v.leaves);
        const double shake=gust<2.5?sin(gust*15)*exp(-gust*1.8):0;
        const double air=(windy?.63:.24)*sin(2.04*t)+.14*sin(3.1*t);
        constexpr int branch[][2]={{47,97},{100,44},{153,96},{197,72}};
        for(int i=0;i<4;i++){
            const double sway=air+.19*sin(t*1.62+i*1.7)+shake*(1.22+.1*i);
            draw(Part(Twig0+i),Sprig,key(Sprig,.5+.5*sway),branch[i][0]+3*sway,
                 branch[i][1]+1.5*sway,light,.93,i%2!=0);
        }
        auto a=bough::fruit(appleAge,air*3);
        if(v.pickAppleAt>=v.appleAt&&appleAge<4.8)a.opacity=a.shadow=0;
        if(a.shadow>.002)draw(WindfallShade,AppleShade,0,a.x,242,0,a.shadow);
        draw(Windfall,OrchardApple,key(OrchardApple,.5+a.angle*.5),a.x,a.y,light,a.opacity);
        for(int j=0;j<3;j++){
            double u=fmod(t/(windy?5.:12.)+.33*j,1.);
            if(u>.57)continue;
            u/=.57;
            double px=86+33*j+(windy?179:91)*u+12*sin(u*9+j);
            draw(Part(Leaf0+j),Drift,int(u*31+j*4)%16,px,72+19*j+107*u+7*sin(12*u+j),
                 light,.88*sin(pi*u));
        }
    }
    if(!compact){
    if(!customGround&&(light||v.peek>=0)&&!v.lampOff){
        double f=(night?.9:.64)+.035*sin(t*1.8)+.02*sin(t*.6);
        // The window and porch lamp have different centres in each painting.
        struct Lamps{int wx,wy,px,py;};
        constexpr Lamps lights[]={{400,134,314,107},{395,139,314,99},{392,138,311,98},
                                   {395,137,314,98},{398,136,314,98},{400,134,312,103}};
        auto [wx,wy,px,py]=lights[v.zone];
        at(Glow,wx-66,wy-66,f);at(Glow,px-66,py-66,f*.69);
        if(!v.zone)at(Pane,298,77,night?.95:.72);
        else {
            at(PinLight,px-5,py-7,.9);
            // Keep the mullions visible between four amber pools of light.
            for(int i:{-1,1})for(int j:{-1,1}){
                at(Fly,wx-12+i*9,wy-12+j*7,night?.84:.46);
                at(Fly,wx-12+i*6,wy-12+j*7,night?.63:.3);
            }
        }
        at(Fly,px-12,py-12,.91);at(Glow,px-60,py-11,f*.44);
    }
    draw(SkyDisk,Sun,light,245,66);
    // Reflections follow the pond, including an extra wave after logging a habit.
    for(int i=0;i<4;i++){
        double u=382+13*i+2*sin(t+i),pondY=273+7*(i%3);
        at(Glint,u-10,pondY,.25+.22*sin(2*t+i*1.7));
        double rippleAge=t-std::max(v.logged,v.tapWater);
        if(v.rain||rippleAge<1.9){
            double f=fmod(t*(.81+i*.095)+i*.31,1.);
            draw(Part(Ring0+i),Rings,key(Rings,f),u,pondY,0,sin(pi*f)*(rippleAge<1.9?.94:.68));
        }
    }
    double dart=unit((t-v.tapWater)/1.8);
    double swim=t*.41+3.3*ease(dart);
    at(sin(9*t)>0?Fish:FishTail,399+23*cos(swim),277+6*sin(swim),(.56+.24*dart)*unit(4*sin(swim)));
    double boat=t-v.boat;
    if(boat>=0&&boat<23){
        at(BoatArt,389-24*cos(.273*boat),270+4*sin(boat*1.42),ease(boat*2)*ease(23-boat));
    }
    if(garden){
    if(light||g.running||v.reading)at(Glow,270,155,g.running||v.reading?.82:.44);
    draw(Reading,book,page,336,243,g.running?0:light);
    if(g.favorite||g.running||v.reading)at(BookmarkArt,344,213+1.8*sin(t*1.25),.94);
    const double pour=t-v.pour;
    int china=g.drink&&pour<3.45?2+int(unit(pour/3.45)*27):g.drink==2?1:0;
    draw(TeaTable,China,china,96,221,light);
    if(g.drink==3){
        at(Berry,103,186,ease(pour*2));at(Star,91,159+sin(t*2)*3,.5+.46*sin(t*2));
    }
    if(g.drink==1&&pour>.75)at(Steam,83,156,.34+.19*sin(t*2.));
    for(int j=0;g.drink&&j<3;j++){
        double f=fmod(t*.46+j/3.,1.);
        at(Steam,84+4*sin(t*1.7+j*2),164-25*f,sin(pi*f)*.8*ease((pour-.6)*2));
    }
    }
    }
    if(v.form!=3){
    if(v.form==2){
        at(Shade,x-47,y-11,.63);
        if((!v.resting||v.cover>0)&&v.activity!=life::Doze&&!v.meditation){
            double dx=g.drink&&!v.reading&&!g.running?168.:190.;
            if(v.reading||g.running||!g.drink){
                at(Glow,dx-66,y-93,.51);draw(Reading,book,page,dx,y+3,0);
            }else {
                double ageTea=t-v.pour;
                int china=ageTea<3.45?2+int(unit(ageTea/3.45)*27):g.drink==2?1:0;
                draw(TeaTable,China,china,dx,y,light);
                at(Steam,dx-10,y-67+6*sin(t),.7);
            }
        }
    }
    if(v.form!=1&&(v.activity==life::Doze||v.resting))at(Cushion,x-43,y-15,v.curl);
    double landing=(t-v.dropAt)/.48;
    if(v.lift>0)at(Shade,x-47,y-12,.68*v.lift);
    double lift=v.lift*13-(landing<1?2*sin(pi*landing):0);
    if(legacyCat&&!v.pet){
        at(Body,x-37,y-49);at(v.asleep||pet<1||fmod(t,4)<.18?Blink:Face,x-27,y-69+sin(2*t));
    }else{
        Clip c=Rest;int n=int(v.idlePhase*14.)%Rest.count;
        if(v.curl>=1){c=Sleep;n=int(fmod(t,3.8)*Sleep.count/3.8)%Sleep.count;}
        else if(v.curl>0){c=Settle;n=key(c,v.curl);}
        else if(v.turn>0){c=Turn;n=key(c,v.turn);}
        else if(v.gait>=1){c=Stride;n=int(v.stride*c.count)%c.count;}
        else if(v.gait>0){c=Stand;n=key(c,v.gait);}
        else if(v.stretch>0){c=Stretch;n=key(c,v.releasing?1-v.stretch*.5:v.stretch*.5);}
        else if(v.activity==life::Hello&&v.hello>=0&&pet>=1.4){c=Greet;n=key(c,(t-v.hello)/2.35);}
        else if(pet<1.4){c=Nuzzle;n=key(c,pet/1.4);}
        const bool reached=v.activity==life::Chase&&std::abs(x+(compact?88:0)-v.goal)<2&&age<5;
        if(reached&&!v.walking&&v.turn==0&&v.curl==0&&age>1){
            c=Nuzzle;n=key(c,fmod(age-1,1.35)/1.35);
        }
        if(!v.pet&&c.first==Rest.first&&v.activity==life::Free){
            if(orchardView&&appleAge>=0&&appleAge<2.15&&!v.reading&&!g.running&&!v.resting&&!v.meditation&&!g.drink){
                if(!v.right){c=FollowApple;n=key(c,appleAge/2.15);}
                else {c=Watch;n=key(c,.5+.5*sin(pi*appleAge/2.15));}
            }
            else if(t-v.wash<3.3){c=Wash;n=key(c,(t-v.wash)/3.3);}
            else if(t-v.nearAt<1.6){c=Watch;n=key(c,.5+(v.right?-.5:.5)*v.look);}
            else if((v.reading||g.running)&&!v.pausedReading){c=Study;n=key(c,v.studyPhase/4.2);}
        }
        constexpr int offsets[]={0,DogRest.first-Rest.first,LambRest.first-Rest.first,RabbitRest.first-Rest.first};
        if(v.lift>0){
            constexpr Clip held[]={Carry,DogCarry,LambCarry,RabbitCarry};
            c=held[v.pet];n=v.lift<1?int(round(v.lift*8)):16+int(round((v.right?-7:7)*v.swing));
        }else if(v.activity==life::Snack||(v.activity==life::Offer&&v.reach>0)){
            constexpr Clip chew[]={Nibble,DogNibble,LambNibble,RabbitNibble};
            c=chew[v.pet];n=key(c,v.activity==life::Offer?.11*v.reach:
                std::max(.11*v.reach,age/2.6));
        }else if(c.first==Rest.first&&season::attentive(v)&&!compact&&
                 !customGround&&t-v.leaves>=0&&t-v.leaves<2.25&&(v.zone||v.pet)){
            constexpr Clip reactions[]={Watch,DogCurious,LambCurious,RabbitCurious};
            c=reactions[v.pet];
            const double u=(t-v.leaves)/2.25;
            if(!v.pet&&u>.55){c=Nuzzle;n=key(c,(u-.55)/.45);}
            else n=key(c,v.pet?u:.5+(v.right?.5:-.5)*sin(pi*u/.55));
        }else if(v.pet&&c.first==Rest.first&&t-v.nearAt<1.6&&v.activity==life::Free){
            constexpr Clip watch[]={Watch,DogWatch,LambWatch,RabbitWatch};
            c=watch[v.pet];n=key(c,.5+(v.right?-.5:.5)*v.look);
        }else c.first+=offsets[v.pet];
        draw(Malt,c,n,x,y-lift,compact?0:night&&x>290?1:light,1.,v.right);
    }
    if(v.activity==life::Hello&&v.hello>=0){
        double d=t-v.hello;
        for(int i=-1;i<=1;i+=2){
            double phase=unit((d-.28-.19*i)/1.58);
            at(Star,x-7+i*(29+12*phase),y-59-23*phase,sin(phase*pi));
        }
    }
    if(!v.dragged&&pet<1.4)at(Heart,x-8+5*sin(pet*5),y-79-23*pet,1.5-pet);
    if(v.activity==life::Chase){
        double f=ease(age/1.45),end=v.goal+(v.goal<200?-27:27);
        double tx=v.origin+(end-v.origin)*f-(compact?88:0),ty=(compact?128:222)-38*std::abs(sin(2.5*pi*f))*(1-f);
        if(v.pet>=2)ty-=27+6*sin(age*4);
        // Lift the toy from its landing point, follow the muzzle through the turn,
        // then lower it to the ground as the companion settles.
        double fetch=ease((age-4.17)/.78),drop=ease((age-8.17)/.62);
        double side=(v.right?1.:-1.)*(1.-ease(v.turn));
        tx+=fetch*(x+side*(15+10*v.gait)-tx);
        ty+=fetch*(y-27-4*v.gait+22*drop-ty);
        draw(Plaything,Toy,v.pet,tx,ty,light,ease(age*4)*ease(9-age));
    }
    if(v.activity==life::Offer){
        double px=v.carryingFood?v.foodX:v.dishX(),py=v.carryingFood?v.foodY:v.dishY()+1.6*sin(age*3);
        if(!v.carryingFood){
            const double settle=ease((t-v.missAt)/.32);
            px=v.foodX+(px-v.foodX)*settle;
            py=v.foodY+(py-v.foodY)*settle-9*sin(pi*settle);
            at(Glow,px-66,py-66,.58);
        }
        draw(Bite,Treat,v.pet,px,py,compact?0:light);
    }
    if(v.activity==life::Snack){
        const double side=v.right?1.:-1.,f=ease(age/.49);
        const double px=x+side*(v.pet?16:12),py=y-(v.pet?21:26)+1.6*sin(15*age);
        int portion=age<.59?0:age<1.04?1:2;
        if(age<1.57)draw(Bite,Portion,v.pet+4*portion,v.foodX+(px-v.foodX)*f,v.foodY+(py-v.foodY)*f,
            compact?0:light,ease((1.57-age)*6));
        at(Heart,x-10+side*6,y-77-(age-1.58)*13,ease((age-1.58)*3.8)*ease((2.62-age)*2.5));
    }
    if(v.activity==life::Come)at(Heart,x-9,y-89,.55+.35*sin(age*3));
    }
    if(!compact){
    if(garden){
    double time=t-v.bubbles;
    if(time>=0&&time<12){
        for(int j=0;j<5;j++){
            double phase=fmod(time*.25+j*.2,1.);
            at(BubbleArt,147+32*j+12*sin(j+time),168-119*phase,.62*sin(pi*phase)*ease(12-time));
        }
        if(v.bubblesOn){
            at(Fly,v.bubbleX-12,v.bubbleY-12,.68);
            at(BubbleArt,v.bubbleX-12,v.bubbleY-12);
        }
    }
    double burst=t-v.burst;
    if(burst>=0&&burst<.78)for(int j=0;j<7;j++){
        double radius=8+33*ease(burst);
        at(Fly,v.bubbleX-12+radius*cos(2*pi*j/7),v.bubbleY-12+radius*sin(2*pi*j/7),ease(1-burst*1.25));
    }

    for(int i=0;i<life::plots;i++){
        const auto b=g.beds[i];
        const int bx=119+i*44,by=273+i*5;
        const double water=t-v.watered[i],pick=t-v.picked[i],sow=t-v.sow[i];
        int stage=0;
        if(b.kind){
            int total=life::duration(b.kind);
            if(b.left<0)stage=1;
            else if(b.left==0)stage=4+b.kind;
            else stage=2+std::clamp((total-b.left)*3/total,0,2);
        }
        draw(Part(PlotA+i),BedArt,stage,bx,by,light);
        if(sow<.55&&stage==1)at(Grain,bx-5,by-8-30*(1-ease(sow/.55)),1.);
        if(water<1.6&&stage>=2){
            double a=ease(water*5)*ease((1.6-water)*3);
            at(Can,bx-2,by-61-5*(1-a),a);
            for(int k=0;k<5;k++){
                double f=fmod(water*2.7+k*.2,1.);
                at(Dew,bx-4+4*sin(k*3.),by-48+f*36,a*sin(pi*f));
            }
        }
        if(pick<1.05){
            for(int k=0;k<3;k++){
                const double f=ease((pick-.10*k)/.8);
                const double u=bx+(293-bx)*f+(k-1)*7;
                const double h=by+(286-by)*f-43*sin(pi*f);
                at(v.pickedKind[i]==1?Fruit:v.pickedKind[i]==3?Berry:CarrotArt,u-9,h-19,unit((1-f)*6));
            }
        }
    }
    const int fill=int(g.stock[0]>0)+2*int(g.stock[1]>0)+4*int(g.stock[2]>0);
    draw(Hamper,Basket,fill,293,291,light);
    const double toss=t-v.pickAppleAt;
    if(orchardView&&toss>=0&&toss<1.14){
        const double f=unit(toss/.78);
        draw(Windfall,OrchardApple,key(OrchardApple,.8-.76*f),
             114+179*ease(f),233+54*f-37*sin(pi*f),light,ease((.78-toss)*10));
        if(toss>.63)at(Star,286,266-21*(toss-.63),sin(pi*(toss-.63)/.51));
    }
    if(g.stock[2])at(Star,295,265,.4+.39*cos(t*2.3));
    }
    bool snow=v.zone==3;
    if(v.zone)atlas.load(sprites[SeasonBit],Flurry,snow?0:v.zone==4?1:v.zone==5?2:3,scale);
    if(v.zone&&!customGround)season::paint(v,t,at,draw);
    else if(t-v.leaves<3.6)for(int i=0;i<11;i++){
        double d=unit((t-v.leaves-.08*i)/2.7);
        at(v.zone?SeasonBit:Petal,74+5*i+28*sin(d*5+i),86+130*d,sin(pi*d));
    }
    if(g.weather==3){
        for(int j=0;j<3;j++){
            double a=fmod(t*(.21+.03*j)+.37*j,1.);
            at(WindLine,48+237*a,91+j*31+6*sin(a*6+j),.64*sin(pi*a));
        }
        for(int j=0;j<11;j++){
            double a=fmod(t*(.12+.012*(j%4))+j*.357,1.);
            at(v.zone?SeasonBit:Petal,53+324*a,85+(j*37)%140+17*sin(a*7+j),sin(pi*a)*.8);
        }
    }
    if(snow&&v.rain){
        for(int j=0;j<44;++j){
            double f=fmod(t*(.127+.019*(j%4))+j*.217+j*j*.173,1.);
            double u=55+(j*73)%370+12*sin(6*f+j);
            at(SeasonBit,u,21+f*271,(.5+.12*(j%4))*sin(pi*f));
        }
    }else if(!v.rain&&!night&&!snow){
        if(v.zone!=2||t-v.leaves>7)at(sin(16*t)>0?Wing:Butterfly,122+37*cos(t*.61),124+16*sin(t*.95)+4*sin(t*4));
        for(int i=0;i<(v.zone>=4?10:orchardView?0:3);i++){
            double f=fmod(t*(.089+.012*(i%3))+i*.327,1.);
            at(v.zone?SeasonBit:Petal,58+(43*i)%172+19*sin(f*8+i)+27*f,67+f*190,.86*sin(f*pi));
        }
    }else if(v.rain){
        for(int i=0;i<64;i++){
            double f=fmod(t*(.9+.06*(i%5))+i*i*.21723+i*.139,1.);
            double u=68+(i*79)%376-24*f,h=124+f*174;
            if(h<(u>215?188:154)||u<55||u>432||std::abs(u-x)<31&&h<y)continue;
            at(Drizzle,u,h,.69*sin(pi*f));
        }
    }
    if(light||v.zone==2)for(int i=0;i<(v.zone==2?14:8);i++){
        double px=49+(i*107)%365+9*sin(t*(.68+.04*(i%5))+i);
        double py=181+sin(i*2.8)*57+11*cos(t*1.24+i);
        double fade=unit((std::hypot(px+12-x,py+12-y+38)-30)/28);
        at(Fly,px,py,(.4+.39*cos(i*2+t*1.4))*fade);
    }
    }
    if(v.guiding){
        double cx=compact?(x<144?220:68):234,cy=compact?82:134;
        double phase=unit(v.breath)*15;
        int i=int(phase);
        at(Glow,cx-66,cy-66,.46+.36*v.breath);
        at(Stem,cx-33,cy+5);
        at(Part(Bloom0+i),cx-52,cy-52);
        if(i<15)at(Part(Bloom0+i+1),cx-52,cy-52,phase-i);
    }
    if(!v.label.empty())at(Notice,compact?-24:72,1);
}
