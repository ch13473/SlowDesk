#pragma once
#include <windows.h>
#include <memory>
#include <vector>
#include <cstdint>
#include <string>
#include "core/scene.hpp"
struct Renderer {
    virtual ~Renderer()=default;
    virtual HRESULT draw(const Scene&,POINT pos)=0;
    virtual std::wstring device()const=0;
};
struct GpuDevice;
class RendererFactory {
    std::shared_ptr<GpuDevice> device;
public:
    void trim(){device.reset();}
    std::unique_ptr<Renderer> create(bool gpu,HWND window,const Scene&);
};
