#pragma once
#include <windows.h>
#include <filesystem>
#include <array>
#include <optional>
#include <string>
#include <cstdint>

namespace focus {
enum class Mode {Idle,Study,Read,Work,Write,Deep,Free,Rest,Meditate,Sleep};
enum class Event {None,Break,Resume,Done};

struct State {
    Mode mode=Mode::Idle;
    bool active{},paused{},resting{},showTimer=true,guide{},chime{},readOnly{};
    double pulse{};
    int remaining=-1,elapsed{},round=1,rounds=1;
    std::wstring label;
    std::int64_t today{},total{};
};

class Companion {
public:
    explicit Companion(const std::filesystem::path& dataDir);
    Companion(const Companion&)=delete;
    Companion& operator=(const Companion&)=delete;
    void menu(HMENU root) const;
    bool command(int id,HWND owner);
    Event update(bool available);
    // Deterministic test path. No external command to accelerate production time.
    Event advance(int seconds,bool available);
    void flush() noexcept;
    const State& state() const {return view;}
    bool setPlan(int studyMinutes,int restMinutes,int rounds,int calmMinutes,int inhale,int exhale);

private:
    using Time=std::int64_t;
    struct Plan {
        int study=25,rest=5,rounds=1,calm=3,inhale=4,exhale=6;
        bool timer=true,guide=true,chime{};
        bool valid() const;
    };
    struct Session {
        Mode mode=Mode::Idle;
        int work{},rest{},rounds=1,round=1;
        bool onBreak{};
        Time ms{};
        int limit() const {return onBreak?rest:work;}
    };
    struct Day {int date{}; Time seconds{};};
    struct Record {
        Plan plan;
        Session session;
        Time total{};
        std::array<Day,14> days{};
        Time revision{};
        std::string encode() const;
        bool decode(const std::string& data);
    } rec;
    State view;
    std::filesystem::path root;
    std::optional<std::string> original,backup;
    bool available=true,manual{},dirty{},recovered{};
    Time previous{},unwritten{};
    int today{};
    void load() noexcept;
    void begin(Mode mode,int work=0,int rest=0,int rounds=1);
    void credit(int seconds);
    void refresh();
    void step(Time millis,Event& event);
    Event next();
    Event tick(Time millis,bool enabled);
    static INT_PTR CALLBACK edit(HWND,UINT,WPARAM,LPARAM);
    bool options(HWND);
};
}
