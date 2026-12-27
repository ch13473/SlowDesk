#pragma once
#include <windows.h>
#include <filesystem>
#include <memory>

namespace sound {
// Called from the UI thread. No capture, input hook or global volume control.
enum class OutputMode { Normal, Offline, SilentEndpoint };
class Engine {
    struct State;
    std::unique_ptr<State> impl;
public:
    explicit Engine(const std::filesystem::path& data, OutputMode output=OutputMode::Normal);
    ~Engine();
    Engine(const Engine&)=delete;
    Engine& operator=(const Engine&)=delete;
    bool importWave(const std::filesystem::path& path);
    void menu(HMENU root);
    void command(int id, HWND owner);
    // Activities 0 living, 1 studying, 2 reading, 3 resting, 4 meditating, 5 sleeping.
    void update(int zone,int light,bool rain,int activity,bool suppressed,int drink=0);
    void cue(int type);
    // 0 off, 1 rendering, 2 suspended by policy, 3 output changed, 4 starting.
    int status() const;
};
}
