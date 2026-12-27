#pragma once
#include "garden.hpp"
#include <string>
namespace life {
enum Spot {Plot1,Plot2,Plot3,Plot4,Cup,Book,Pond,Sky,BasketSpot,WindowLight,Canopy,GroundApple,Cat,Bubble,Food,Spots,None};
struct Area {int x,y,w,h;};
inline constexpr Area areas[]={{97,247,44,40},{141,252,44,40},{185,257,44,40},{229,262,44,40},
    {58,178,76,48},{303,202,66,47},{363,257,86,53},{223,43,44,46},{274,268,40,40}};
enum Activity {Free,Chase,Snack,Come,Bubbles,Doze,Stroll,Boat,Hello,Offer};
inline constexpr const wchar_t* zoneNames[]={L"苹果树下",L"风车草原",L"萤火森林",L"初雪木屋",L"春暖花开",L"秋色璀璨"};
inline constexpr const wchar_t* petNames[]={L"麦芽",L"太妃",L"云朵",L"米糕"};
inline constexpr const wchar_t* animals[]={L"橘猫",L"小狗",L"小白羊",L"垂耳兔"};
inline constexpr const wchar_t* toys[]={L"追毛线球",L"追彩球",L"追风铃",L"追小花"};
inline constexpr const wchar_t* treats[]={L"小鱼干",L"狗饼干",L"三叶草",L"小胡萝卜"};
inline constexpr const wchar_t* greetings[]={L"举爪招手",L"歪头握手",L"点头问好",L"侧耳听听"};
inline constexpr Area landmarks[]={{36,50,156,85},{54,30,106,106},{44,37,144,122},
    {43,48,117,115},{33,41,166,95},{32,43,166,95}};
inline constexpr const wchar_t* gestures[]={L"轻摇树梢  ·  看苹果落地",L"拨动风车  ·  借一阵风",
    L"轻点杉树  ·  唤来流萤",L"摇落松雪  ·  堆个雪人",L"摇落樱花  ·  送你一朵",L"轻摇枫树  ·  寻找小刺猬"};
struct World {
    int zone{},pet{};
    bool quietView{},restricted{},sleepy{},lampOff{},dragged{},reading{},resting{},meditation{},guiding{};
    int form{},touch{},hour{};
    double lift{},swing{},pull{},movedAt=-40,swingRate{},look{},idlePhase{},studyPhase{};
    double peekBook=-40,cover{},pageAt=-40,pageDue=-1,strokeAt=-40;
    bool pausedReading{};
    bool table()const{return form==2&&!resting&&!meditation&&(!game.drink||reading||game.running)&&activity!=Doze;}
    double breath{},gaze{},nearAt=-40,dropAt=-40,wash=-40,wake=-40,tapWater=-40,leaves=-40,peek=-40;
    std::wstring timer;
    bool compact()const{return form==1||form==2;}
    Activity activity=Free;
    double since{},origin=192,goal=192,boat=-40,bubbles=-40,burst=-40;
    double foodX{},foodY{},reach{},biteAt=-40,missAt=-40;
    bool carryingFood{};
    int dishX()const{return catX+(right?54:-54);}
    int dishY()const{return catY-57;}
    int bubbleX{},bubbleY{};
    bool bubblesOn{};
    Game game;
    int light{},catX=192,catY=232;
    double hello=-1,appleAt=-40,pickAppleAt=-40;
    bool appleReady{},externalGarden{};
    int snowStage{};
    double millPhase{},millBoost{};
    double gait{},curl{},stride{},stretch{},turn{};
    bool right{},releasing{};
    double sow[plots]{-10,-10,-10,-10},watered[plots]{-10,-10,-10,-10},picked[plots]{-10,-10,-10,-10};
    int pickedKind[plots]{};
    double opened=-10,logged=-10;
    bool rain{},asleep{},walking{};
    double pour=-10;
    std::wstring label;
    Area area(int i)const{
        if(i==Food)return activity==Offer&&form!=3?Area{dishX()-17,dishY()-17,34,34}:Area{};
        if(compact()&&i!=Cat){
            if(i==Book&&table())return {161,101,58,39};
            return {};
        }
        if(i==WindowLight)return {380,107,45,45};
        if(i==GroundApple)return appleReady&&!quietView&&!meditation&&form==0&&!zone&&!externalGarden?Area{103,226,22,20}:Area{};
        if(i==Canopy)return externalGarden?Area{64,71,66,60}:landmarks[zone];
        if(form==3&&i!=Pond&&i!=Sky)return {};
        if(i==Bubble)return bubblesOn&&!meditation?Area{bubbleX-13,bubbleY-13,26,26}:Area{};
        if((quietView||meditation)&&i!=Cat&&i!=Sky)return {};
        if(i==Cat){
            const int low=int(curl*22+stretch*16);
            return {catX-35,catY-69+low-int(lift*11),70,72-low+int(lift*6)};
        }
        return areas[i];
    }
    int spot(int x,int y)const{
        for(int i=Spots-1;i>=0;--i){
            auto a=area(i);
            if(x>=a.x&&x<a.x+a.w&&y>=a.y&&y<a.y+a.h)return i;
        }
        return None;
    }
};
}
