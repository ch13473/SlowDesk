#pragma once
#include <cstdint>
#include <algorithm>
namespace life {
using Seconds=std::int64_t;
enum Action {Tomato,Carrot,Strawberry,Water,Collect,Tea,Coffee,Cancel,Read,Finish,Log,Toggle,Period,Disable,Weather,BerryTea,Bookmark,Unmark};
struct Bed {int kind{},left{};}; // 0 empty, 1 tomato, 2 carrot, 3 strawberry. -1 seconds means dry seed.
constexpr int duration(int crop){return crop==1?30:crop==2?60:90;}
constexpr bool index(int i){return i>=0&&i<3;}
constexpr int light(int hour){return hour<6||hour>=20?2:hour>=17?1:0;}
constexpr bool period(int minutes){return minutes==1||minutes==10||minutes==20||minutes==30||minutes==45||minutes==60;}
inline constexpr int plots=4;
struct Game {
    Seconds revision{},stamp{};
    Bed beds[plots]{};
    int stock[3]{},drink{},breakLeft{},cups{};
    int favorite{},reading{},history[5]{};
    Seconds total{};
    bool running{};
    int habits[3]{},mask{},minutes=20,weather{};
    bool act(Action,int arg=0);
    void advance(int seconds,int active);
    int offline(Seconds utc);
    bool pending()const;
};
struct Reminders {
    int elapsed{},next{};
    int tick(const Game&,int dt,bool available);
};
}
