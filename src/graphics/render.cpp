#include "render.hpp"
#include <wrl/client.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <algorithm>
using Microsoft::WRL::ComPtr;
namespace {
void check(HRESULT result){ if(FAILED(result)) throw result; }
class Cpu final:public Renderer {
    HWND hwnd;
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ old{};
    Pixel* pixels{};
public:
    Cpu(HWND w,const Sprite& img):hwnd(w){
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),img.w,-img.h,1,32,BI_RGB};
        dc=CreateCompatibleDC(nullptr);
        if(!dc)throw E_OUTOFMEMORY;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&pixels),nullptr,0);
        if(!bitmap){DeleteDC(dc);throw E_OUTOFMEMORY;}
        old=SelectObject(dc,bitmap);
        if(!old){DeleteObject(bitmap);DeleteDC(dc);throw E_FAIL;}
    }
    ~Cpu(){SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);}
    std::wstring device()const override{return L"A  ·  CPU / Layered";}
    HRESULT draw(const Scene& scene,POINT pos) override{
        const auto &bg=scene.sprites[Ground];
        memcpy(pixels,bg.pixels.data(),bg.pixels.size()*4);
        // Premultiplied source-over; all positions are integer physical pixels.
        for(const auto &p:scene.poses){
            const auto &s=scene.sprites[p.part];
            unsigned k=unsigned(p.alpha*255+.5f);
            const int x0=std::max(0,-p.x),x1=std::min(s.w,bg.w-p.x);
            if(x0>=x1)continue;
            for(int y=std::max(0,-p.y);y<std::min(s.h,bg.h-p.y);y++){
                const auto* from=s.pixels.data()+y*s.w;
                auto* dest=pixels+(y+p.y)*bg.w+(p.x+x0);
                for(int x=x0;x<x1;x++,dest++){
                    Pixel src=from[x];
                    if(!src)continue;
                    auto &dst=*dest;
                    if(k==255 && (src>>24)==255){dst=src;continue;}
                    unsigned inv=255-((src>>24)*k+127)/255;
                    // Two 16-bit lanes. The sum stays below 65536 for premultiplied pixels.
                    auto blendPair=[=](Pixel a,Pixel b){
                        constexpr unsigned mask=0xff00ff;
                        unsigned v=(a&mask)*k+(b&mask)*inv+0x800080;
                        return ((v+((v>>8)&mask))>>8)&mask;
                    };
                    dst=blendPair(src,dst)|(blendPair(src>>8,dst>>8)<<8);
                }
            }
        }
        SIZE size{bg.w,bg.h}; POINT origin{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        if(UpdateLayeredWindow(hwnd,nullptr,&pos,&size,dc,&origin,0,&blend,ULW_ALPHA))return S_OK;
        DWORD code=GetLastError(); return code?HRESULT_FROM_WIN32(code):E_FAIL;
    }
};
}
struct GpuDevice {
    ComPtr<ID3D11Device> d3d;
    ComPtr<ID2D1Device> d2;
    ComPtr<IDXGIDevice> dx;
    ComPtr<IDXGIFactory2> factory;
    ComPtr<IDCompositionDevice> comp;
    std::wstring name;
    GpuDevice(){
        check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr,0,D3D11_SDK_VERSION,&d3d,nullptr,nullptr));
        check(d3d.As(&dx));
        ComPtr<IDXGIAdapter> adapter;check(dx->GetAdapter(&adapter));
        DXGI_ADAPTER_DESC desc{};check(adapter->GetDesc(&desc));
        name=std::wstring(L"B  ·  ")+desc.Description;
        check(adapter->GetParent(IID_PPV_ARGS(&factory)));
        check(D2D1CreateDevice(dx.Get(),nullptr,&d2));
        check(DCompositionCreateDevice(dx.Get(),IID_PPV_ARGS(&comp)));
    }
};
namespace {
class Gpu final:public Renderer {
    std::shared_ptr<GpuDevice> dev;
    ComPtr<ID2D1DeviceContext> ctx;
    ComPtr<IDXGISwapChain1> chain;
    ComPtr<IDCompositionTarget> target;
    ComPtr<IDCompositionVisual> visual;
    ComPtr<ID2D1Bitmap1> images[Count];
    unsigned versions[Count]{};
public:
    ~Gpu(){
        ctx->SetTarget(nullptr);
        target->SetRoot(nullptr);
        visual->SetContent(nullptr);
        dev->comp->Commit();
    }
    Gpu(HWND hwnd,const Scene& scene,std::shared_ptr<GpuDevice> shared):dev(std::move(shared)){
        DXGI_SWAP_CHAIN_DESC1 sc{};
        sc.Width=scene.sprites[Ground].w;sc.Height=scene.sprites[Ground].h;
        sc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sc.BufferCount=2;
        sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        sc.Scaling=DXGI_SCALING_STRETCH;sc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
        check(dev->factory->CreateSwapChainForComposition(dev->d3d.Get(),&sc,nullptr,&chain));
        check(dev->d2->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&ctx));
        ComPtr<IDXGISurface> surface;check(chain->GetBuffer(0,IID_PPV_ARGS(&surface)));
        auto format=D2D1::PixelFormat(sc.Format,D2D1_ALPHA_MODE_PREMULTIPLIED);
        auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET|D2D1_BITMAP_OPTIONS_CANNOT_DRAW,format);
        ComPtr<ID2D1Bitmap1> buffer;check(ctx->CreateBitmapFromDxgiSurface(surface.Get(),&props,&buffer));
        ctx->SetTarget(buffer.Get());ctx->SetDpi(96,96);
        props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,format);
        for(int i=0;i<Count;i++){
            auto &s=scene.sprites[i];
            check(ctx->CreateBitmap(D2D1::SizeU(s.w,s.h),s.pixels.data(),s.w*4,&props,&images[i]));
        }
        check(dev->comp->CreateTargetForHwnd(hwnd,TRUE,&target));
        check(dev->comp->CreateVisual(&visual));
        check(visual->SetContent(chain.Get()));check(target->SetRoot(visual.Get()));check(dev->comp->Commit());
    }
    std::wstring device()const override{return dev->name;}
    HRESULT draw(const Scene& s,POINT) override{
        for(int i=0;i<Count;i++){
            auto& img=s.sprites[i];
            if(img.version!=versions[i]){
                auto hr=images[i]->CopyFromMemory(nullptr,img.pixels.data(),img.w*4);
                if(FAILED(hr))return hr;
                versions[i]=img.version;
            }
        }
        ctx->BeginDraw();ctx->Clear(D2D1::ColorF(0u,0.f));
        auto paint=[&](Pose p){
            auto &img=s.sprites[p.part];
            D2D1_RECT_F r{float(p.x),float(p.y),float(p.x+img.w),float(p.y+img.h)};
            ctx->DrawBitmap(images[p.part].Get(),&r,p.alpha,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR,nullptr);
        };
        paint({Ground,0,0,1});
        for(auto p:s.poses)paint(p);
        HRESULT result=ctx->EndDraw();
        if(FAILED(result))return result;
        return chain->Present(0,0);
    }
};
}
std::unique_ptr<Renderer> RendererFactory::create(bool gpu,HWND w,const Scene& s){
    if(gpu){
        if(!device)device=std::make_shared<GpuDevice>();
        return std::make_unique<Gpu>(w,s,device);
    }
    return std::make_unique<Cpu>(w,s.sprites[Ground]);
}
