#include "assets.hpp"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
namespace {
using Microsoft::WRL::ComPtr;
struct Slot {Part id; const wchar_t* name;UINT w,h;};
constexpr Slot slots[]{
    {Ground,L"garden.png",480,360},{Body,L"body.png",86,54},
    {Face,L"face.png",56,46},{Blink,L"blink.png",56,46},
    {Heart,L"heart.png",22,22},{Steam,L"steam.png",16,27},
    {Butterfly,L"butterfly.png",24,20},{Wing,L"wing.png",24,20},
    {Glint,L"glint.png",25,5},{Petal,L"petal.png",12,10}
};
static_assert(std::size(slots)==Notice);
struct File {HANDLE h;~File(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}};
void check(HRESULT hr){if(FAILED(hr))throw hr;}
void decode(const wchar_t* path,Slot slot,Sprite& dst){
    File file{CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(file.h,&size)||size.QuadPart<33||size.QuadPart>4194304)throw E_INVALIDARG;
    std::vector<BYTE> bytes(size_t(size.QuadPart));
    DWORD n{};
    if(!ReadFile(file.h,bytes.data(),DWORD(bytes.size()),&n,nullptr)||n!=bytes.size())throw E_FAIL;
    auto u32=[&](int i){return UINT(bytes[i])<<24|UINT(bytes[i+1])<<16|UINT(bytes[i+2])<<8|bytes[i+3];};
    if(memcmp(bytes.data(),"\x89PNG\r\n\x1a\n",8)||u32(8)!=13||u32(12)!=0x49484452||
        u32(16)!=slot.w||u32(20)!=slot.h||bytes[24]!=8||bytes[25]!=6)throw E_INVALIDARG;
    ComPtr<IWICImagingFactory> factory;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
    ComPtr<IWICStream> stream;check(factory->CreateStream(&stream));
    check(stream->InitializeFromMemory(bytes.data(),n));
    ComPtr<IWICBitmapDecoder> decoder;
    check(factory->CreateDecoder(GUID_ContainerFormatPng,nullptr,&decoder));
    check(decoder->Initialize(stream.Get(),WICDecodeMetadataCacheOnDemand));
    ComPtr<IWICBitmapFrameDecode> frame;check(decoder->GetFrame(0,&frame));
    UINT w{},h{};check(frame->GetSize(&w,&h));
    if(w!=slot.w||h!=slot.h)throw E_INVALIDARG;
    ComPtr<IWICFormatConverter> convert;check(factory->CreateFormatConverter(&convert));
    check(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    ComPtr<IWICBitmapScaler> scaled;check(factory->CreateBitmapScaler(&scaled));
    check(scaled->Initialize(convert.Get(),dst.w,dst.h,WICBitmapInterpolationModeFant));
    std::vector<Pixel> candidate(dst.pixels.size());
    check(scaled->CopyPixels(nullptr,dst.w*4,UINT(candidate.size()*4),reinterpret_cast<BYTE*>(candidate.data())));
    if(std::none_of(candidate.begin(),candidate.end(),[](Pixel p){return (p>>24)>0;}))throw E_INVALIDARG;
    dst.pixels.swap(candidate);
}
}
AssetReport loadOverrides(Scene& scene,const std::filesystem::path& root){
    AssetReport r;
    auto attr=GetFileAttributesW(root.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES)return r;
    if((attr&FILE_ATTRIBUTE_REPARSE_POINT)||!(attr&FILE_ATTRIBUTE_DIRECTORY))return {0,1};
    for(auto slot:slots){
        auto p=root/slot.name;
        auto flags=GetFileAttributesW(p.c_str());
        if(flags==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND)continue;
        try{
            if(flags&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))throw E_INVALIDARG;
            decode(p.c_str(),slot,scene.sprites[slot.id]);++r.loaded;
            if(slot.id==Face||slot.id==Blink||slot.id==Body)scene.legacyCat=true;
            if(slot.id==Ground)scene.customGround=true;
        }catch(...){++r.rejected;}
    }
    return r;
}
