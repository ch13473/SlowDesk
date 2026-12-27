#pragma once
#include "core/model.hpp"
#include "graphics/assets.hpp"
#include "graphics/render.hpp"
#include <shellapi.h>
inline constexpr DWORD floating=WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_LAYERED;
inline constexpr UINT trayMsg=WM_APP+12;
struct Screen {
    HMONITOR handle{};
    Box work{};
    int id{};
    bool primary{};
};
std::vector<Screen> screens();
Screen selectScreen(int id,HMONITOR preferred=nullptr);
int dpiFor(HWND control,Screen screen);
bool fullscreen(HMONITOR monitor,HWND control);
namespace focus {class Companion;}
namespace sound {class Engine;}
namespace life {struct Play;}
void gardenMenus(HMENU,const life::Play&);
int objectMenu(HWND,const life::Play&,int);
struct Tray {
    NOTIFYICONDATAW info{};
    bool added{};
    void init(HWND);
    void update(bool gpu,const Policy&,bool readOnly);
    int menu(const Settings&,const Policy&,const std::wstring& device,bool gpu,
             bool readOnly,AssetReport,bool safe,bool recovered,bool fallback,const life::Play&,const focus::Companion&,sound::Engine&);
    void remove();
};
struct Surface {
    HWND window{};
    std::unique_ptr<Renderer> renderer;
    std::shared_ptr<Scene> scene;
    AssetReport assets;
    bool gpu{};
    ~Surface();
    void create(HWND control,RendererFactory&,const Geometry&,bool useGpu);
    HRESULT draw(const Geometry& g,double elapsed,double sincePet);
    void show(HWND hit,const Policy&,const Geometry&)const;
    void move(HWND hit,const Geometry&)const;
};
