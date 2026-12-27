#pragma once
#include "core/view.hpp"
#include "storage/save.hpp"
#include "core/session.hpp"
namespace life {
inline constexpr int plant=1000,water=1010,harvest=1020,tea=1030,coffee=1031,cancel=1032,
    book=1040,finish=1041,logHabit=1050,toggleHabit=1060,disable=1070,
    setPeriod=1100,setWeather=1200,preview=1210,activity=1300,berry=1400,brew=1410,mark=1420,unmark=1425;
inline constexpr const wchar_t* names[]={L"饮水",L"远眺",L"起身"};
inline constexpr const wchar_t* crops[]={L"空地",L"番茄",L"胡萝卜",L"草莓"};
inline constexpr const wchar_t* skies[]={L"随时间变化",L"晴天",L"小雨",L"轻风"};
inline constexpr const wchar_t* drinks[]={L"",L"清茶",L"咖啡",L"草莓花茶"};
std::wstring durationText(Seconds value);
std::wstring plotText(const Game&,int i);
struct Play {
    Save save;
    World view;
    Reminders reminders;
    std::wstring note;
    double expires{},lastAnimation{},position=192,speed{};
    unsigned seed=4513;
    double decide=9,focusX=192,nap=-1,limber=-1;
    int recent=-1;
    double previousHover=-40,hoverX{},strokeDistance{};
    bool observe(double t,double x);
    bool flip(double t);
    bool feed(double t,double x,double y,bool moved);
    void motion(double t,double dt);
    void coordinates();
    Seconds checkpoint{},lastTick{},offset{};
    int hover=None,popup=None,lighting=-1;
    bool changed{},available{},restored{};
    explicit Play(const std::filesystem::path& dir):save(dir){}
    void start();
    void style(const Settings&);
    void update(const Session&,bool force=false,bool menuElapsed=false);
    void animate(double,bool hold);
    void tell(const std::wstring&,double t,double seconds=3);
    void click(int spot,const Session&);
    void action(int id,const Session&);
    void flush();
    void sky();
    void describe(const Session&);
    Seconds utc()const;
    Seconds ticks()const;
};
}
