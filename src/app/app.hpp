#pragma once
#include "platform/desktop.hpp"
#include "storage/store.hpp"
#include "play.hpp"
#include "focus/focus.hpp"
#include "audio/sound.hpp"
#include "core/session.hpp"

#ifdef SLOWDESK_PROBE
inline constexpr wchar_t controller[]=L"SlowDesk.Stage3.Probe";
inline constexpr wchar_t mutexName[]=L"Local\\SlowDeskP3Probe";
#else
inline constexpr wchar_t controller[]=L"SlowDesk.Controller";
inline constexpr wchar_t mutexName[]=L"Local\\SlowDeskDesktop";
#endif
struct App {
    HWND control{},hit{};
    HPOWERNOTIFY power{};
    UINT shellRestart=RegisterWindowMessageW(L"TaskbarCreated");
    Tray tray;
    Store store;
    std::filesystem::path assets;
    life::Play play;
    int hitX=-100,hitY=-100,bubbleLeft{},bubbleTop{},pressed=life::None;
    focus::Companion study;
    sound::Engine audio;
    void activities();
    double pageCue=-40,biteCue=-40;
    bool foodMoved{};
    void releaseFood();
    int minimal=-1;
    void hitRegion(bool replace=false);
    Session state;
    Policy& p=state.policy;
    RendererFactory factory;
    std::unique_ptr<Surface> surface;
    Geometry g;
    Screen screen;
    ULONGLONG pressStart{};
    POINT anchor{},down{};
    bool dragging{},moved{},showMenu{},safe{},fallback{},frozen{},refresh{};
    double livelyUntil{};
    void engage(){livelyUntil=state.clock.elapsed+3.2;}
    int cadence()const{
        const auto& v=play.view;
        auto t=state.clock.elapsed;
        bool calm=t>=livelyUntil&&!dragging&&v.activity==life::Free&&!v.walking&&v.turn==0&&
            v.stretch==0&&(v.curl==0||v.asleep)&&t-v.bubbles>=12&&t-v.boat>=23;
        return p.budget(state.settings.eco,calm);
    }
    double nextCheck{},trimAt{},retryAt{},missingSince{},worst{};
    int frames{},wakes{},errors{},failures{},layoutFailures{};
#ifdef SLOWDESK_PROBE
    int inject{};
    LRESULT query(WPARAM,LPARAM);
#endif
    explicit App(const std::filesystem::path& path):store(path/"SlowDeskData"),assets(path/"assets"),play(path/"SlowDeskData"),
        study(path/"SlowDeskData"),audio(path/"SlowDeskData"
#ifdef SLOWDESK_PROBE
        ,GetEnvironmentVariableW(L"SLOWDESK_TEST_ENDPOINT",nullptr,0)?sound::OutputMode::SilentEndpoint:sound::OutputMode::Offline
#endif
    ){}
    ~App();
    void sync();
    void layout();
    void save();
    void render(double);
    void run();
    void command(int);
    void drop();
    LRESULT message(HWND,UINT,WPARAM,LPARAM);
    static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM);
};
double now();
