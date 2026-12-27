#include "app/play.hpp"
#include "scene.hpp"
#include "orchard_motion.hpp"
#include "orchard.hpp"
#include "graphics/atlas.hpp"
#include <source_location>
#include <iostream>
#include <stdexcept>
#include <cmath>
void check(bool ok,std::source_location at=std::source_location::current()){
    if(!ok)throw std::runtime_error("invariant failed at line "+std::to_string(at.line()));
}
int main()try{
    life::Play p(L".");
    auto& v=p.view;
    check(v.spot(90,190)==life::Cup&&v.spot(334,228)==life::Book);
    check(v.spot(411,283)==life::Pond&&v.spot(245,66)==life::Sky);
    for(int i=0;i<4;i++)check(v.spot(119+44*i,273+i*5)==i);
    check(v.spot(288,291)==life::BasketSpot);
    v.quietView=true;
    check(v.spot(288,291)==life::None);
    check(v.spot(119,273)==life::None);
    v.bubblesOn=true;v.bubbleX=261;v.bubbleY=127;
    check(v.spot(261,127)==life::Bubble);
    v.bubblesOn=v.quietView=false;
    v.form=1; check(v.spot(119,273)==life::None);
    v.form=3; check(v.spot(v.catX,v.catY-26)==life::None);
    v.form=2;
    check(v.spot(190,120)==life::Book);
    v.resting=true;check(v.spot(190,120)==life::None);v.resting=false;
    v.form=0;
    for(int i=0;i<2400;i++){
        auto x=v.catX,y=v.catY;
        p.animate(i/30.,false);
        check(std::abs(v.catX-x)<=3&&std::abs(v.catY-y)<=3);
        check(v.spot(v.catX,v.catY-24)==life::Cat);
        check(v.spot(334,228)==life::Book);
    }
    v.rain=true;
    for(int i=2400;i<2700;i++)p.animate(i/30.,false);
    check(v.catX>=310&&v.curl>.99);
    auto anchor=v.catX;
    v.game.drink=1;
    for(int i=2700;i<2760;i++)p.animate(i/30.,true);
    check(v.catX==anchor);
    for(int i=2760;i<3000;i++)p.animate(i/30.,false);
    check(v.catX<180&&v.curl==0);
    life::Play hand(L".");
    auto& h=hand.view;
    h.dragged=true;h.pull=1;h.movedAt=0;
    hand.animate(.1,true);check(h.lift>0&&h.lift<1&&h.swing<0);
    hand.animate(.24,true);check(h.lift==1&&h.swing<0);
    h.dragged=false;h.dropAt=.24;
    for(int i=1;i<=20;i++)hand.animate(.24+i*.04,false);
    check(h.lift==0&&std::abs(h.swing)<.04);
    h.reading=true;h.form=2;
    for(int i=0;i<60;i++)hand.animate(1.1+i*.04,false);
    check(h.cover==1&&h.spot(190,120)==life::Book);
    h.reading=false;
    for(int i=0;i<32;i++)hand.animate(3.5+i*.04,false);
    check(h.cover==0);
    // The offering has its own hit area. A missed drag must not eat or move the pet.
    life::Play offer(L".");
    auto& o=offer.view;o.form=1;offer.coordinates();
    o.activity=life::Offer;
    auto plate=o.area(life::Food);
    check(plate.w&&o.spot(plate.x+16,plate.y+16)==life::Food);
    check(o.spot(o.catX,o.catY-35)==life::Cat);
    check(!offer.feed(0,0,0,true)&&o.activity==life::Offer);
    check(offer.feed(.4,o.catX,o.catY-38,true)&&o.activity==life::Snack);
    check(!offer.feed(.5,o.catX,o.catY-38,true)&&!o.area(life::Food).w);
    for(int i=0;i<90;++i)offer.animate(.4+i*.04,false);
    check(o.activity==life::Free&&o.catX==104);
    o.activity=life::Offer;o.since=4;o.form=3;
    check(!o.area(life::Food).w);
    offer.animate(21.,false);check(o.activity==life::Free);
    using namespace orchard;
    Session state;
    check(v.spot(151,111)==life::Canopy);
    state.policy.interactive=true;
    state.clock.elapsed=10;
    p.click(life::Canopy,state);
    check(v.appleAt==10);
    state.clock.elapsed=10.8;p.click(life::Canopy,state);
    check(v.appleAt==10&&v.leaves==10.8);
    check(bough::fruit(.94,0).y==233&&bough::fruit(1.15,0).y==217);
    check(bough::fruit(2,0).shadow==1&&bough::fruit(4.8,0).opacity==0);
    check(bough::fruit(5.6,0).y==111);
    p.animate(12.3,false);check(v.spot(114,233)==life::GroundApple);
    state.clock.elapsed=12.3;
    auto revision=v.game.revision;
    p.click(life::GroundApple,state);
    check(v.pickAppleAt==12.3&&!v.area(life::GroundApple).w&&v.game.revision==revision);
    state.settings.zone=1;p.style(state.settings);p.click(life::Canopy,state);
    check(v.appleAt<0&&v.leaves==12.3);
    for(int i=1;i<6;i++){
        state.settings.zone=i;p.style(state.settings);
        check(v.spot(100,88)==life::Canopy);
        state.clock.elapsed+=1;
        p.click(life::Canopy,state);
        check(v.leaves==state.clock.elapsed&&v.game.revision==revision);
        if(i==3){
            check(v.snowStage==1);
            p.click(life::Canopy,state);check(v.snowStage==1);
            for(int j:{2,3,1}){
                state.clock.elapsed+=.5;p.click(life::Canopy,state);check(v.snowStage==j);
            }
        }else check(!v.snowStage);
    }
    state.settings.zone=0;p.style(state.settings);
    check(v.leaves<0&&v.millBoost==0&&!v.snowStage);
    for(int zone=0;zone<6;zone++)for(int pet=0;pet<4;pet++){
        state.command(400+zone);state.command(410+pet);
        check(state.settings.zone==zone&&state.settings.pet==pet);
    }
    state.command(420);check(state.settings.quietView);
    state.command(8);check(state.settings==Settings{});
    Atlas atlas;
    Sprite s{};
    int frames=0;
    for(auto clip:{Orchard,Rest,Greet,BerryArt,Stride,Turn,Stand,Stretch,Nuzzle,Settle,Sleep,Desk,China,Handle,BedArt,Red,Root,Basket,Warmth,Lamp,Firefly,Rings,Sun,Stroke,Bead,Seed,
        DogRest,DogStride,DogTurn,DogStand,DogStretch,DogNuzzle,DogSettle,DogSleep,DogGreet,
        LambRest,LambStride,LambTurn,LambStand,LambStretch,LambNuzzle,LambSettle,LambSleep,LambGreet,
        RabbitRest,RabbitStride,RabbitTurn,RabbitStand,RabbitStretch,RabbitNuzzle,RabbitSettle,RabbitSleep,RabbitGreet,
        Meadow,Forest,Snow,Spring,Autumn,Toy,Treat,FloatBubble,Raft,Pillow,Flurry,Wash,Watch,Study,Carry,DogCarry,LambCarry,RabbitCarry,Cover,Nibble,DogNibble,LambNibble,RabbitNibble,DogWatch,LambWatch,RabbitWatch,Portion,Sprig,Drift,OrchardApple,AppleShade,FollowApple,Rotor,WinterGuest,Hedge,Sakura,GlowBug,DogCurious,LambCurious,RabbitCurious}){
        for(int j=0;j<clip.count;j++){
            ++frames;
            atlas.load(s,clip,j,1.,j%2,0);
            check(s.w==clip.w&&s.h==clip.h);
            int n=0;
            for(auto px:s.pixels){
                unsigned a=px>>24;
                check((px&255)<=a&&((px>>8)&255)<=a&&((px>>16)&255)<=a);
                n+=a>0;
            }
            check(n>0);
        }
    }
    check(frames==std::size(blocks));
    std::cout<<"PASS "<<frames<<" asset blocks, anchors, mobility, shelter, hold and tea\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
catch(...){std::cerr<<"Asset decoding failed\n";return 2;}
