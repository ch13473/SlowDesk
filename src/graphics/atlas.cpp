#include "atlas.hpp"
#include "core/scene.hpp"
#include <windows.h>
#include <compressapi.h>
#include <algorithm>
#include <cmath>
namespace orchard {
Atlas::Atlas(){
    auto module=GetModuleHandleW(nullptr);
    auto res=FindResourceW(module,MAKEINTRESOURCEW(51),RT_RCDATA);
    if(!res)throw E_FAIL;
    data=static_cast<const BYTE*>(LockResource(LoadResource(module,res)));
    bytes=SizeofResource(module,res);
    DECOMPRESSOR_HANDLE handle{};
    if(!data||!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&handle))throw E_FAIL;
    codec=handle;
}
Atlas::~Atlas(){if(codec)CloseDecompressor(static_cast<DECOMPRESSOR_HANDLE>(codec));}
static Pixel mix(Pixel a,Pixel b,unsigned t){
    constexpr Pixel m=0x00ff00ff;
    auto pair=[=](Pixel x,Pixel y){return ((((x&m)*(256-t)+(y&m)*t)+0x00800080)>>8)&m;};
    return pair(a,b)|(pair(a>>8,b>>8)<<8);
}
void Atlas::load(Sprite& dst,Clip clip,int frame,double scale,bool flip,int light){
    const int index=clip.first+frame;
    if(frame<0||frame>=clip.count||unsigned(index)>=std::size(blocks))throw E_INVALIDARG;
    const int w=std::max(1,int(round(clip.w*scale))),h=std::max(1,int(round(clip.h*scale)));
    if(dst.frame==index&&dst.flipped==flip&&dst.shade==light&&dst.w==w&&dst.h==h)return;
    auto b=blocks[index];
    if(b.start>bytes||b.size>bytes-b.start)throw E_FAIL;
    const int sw=2*clip.w,sh=2*clip.h;
    // Release the large one-off background buffer. All moving sprites share a scratch pad.
    std::vector<Pixel> temp;
    auto& src=sw>400?temp:scratch;
    src.resize(size_t(sw)*sh);SIZE_T got{},n=src.size()*4;
    if(!Decompress(static_cast<DECOMPRESSOR_HANDLE>(codec),const_cast<BYTE*>(data+b.start),b.size,
        src.data(),n,&got)||got!=n)throw E_FAIL;
    dst.w=w;dst.h=h;dst.pixels.resize(size_t(w)*h);
    // At native size, the reference filter takes two rounded byte averages.
    // Do all four premultiplied channels together without per-pixel division.
    auto half=[](Pixel a,Pixel b){return (a|b)-(((a^b)&0xfefefefeu)>>1);};
    if(w==clip.w&&h==clip.h&&light==0){
        for(int y=0;y<h;++y){
            const Pixel* p=src.data()+size_t(2*y)*sw;
            Pixel* row=dst.pixels.data()+size_t(y)*w;
            for(int x=0;x<w;++x,p+=2)
                row[flip?w-1-x:x]=half(half(p[0],p[1]),half(p[sw],p[sw+1]));
        }
    }else for(int y=0;y<h;y++){
        int v=std::clamp(int((y+.5)*sh*256/h)-128,0,(sh-1)*256);
        auto top=src.data()+(v>>8)*sw,bottom=src.data()+std::min((v>>8)+1,sh-1)*sw;
        Pixel* row=dst.pixels.data()+size_t(y)*w;
        for(int x=0;x<w;x++){
            int u=std::clamp(int((x+.5)*sw*256/w)-128,0,(sw-1)*256);
            int l=u>>8,r=std::min(l+1,sw-1);
            auto p=mix(mix(top[l],top[r],u&255),mix(bottom[l],bottom[r],u&255),v&255);
            if(light&&p){
                unsigned a=p>>24,R=p>>16&255,G=p>>8&255,B=p&255;
                if(light==2){R=(R*67+a*6)/100;G=(G*68+a*6)/100;B=(B*72+a*19)/100;}
                else {G=G*91/100;B=B*83/100;}
                p=(a<<24)|(R<<16)|(G<<8)|B;
            }
            row[flip?w-1-x:x]=p;
        }
    }
    dst.frame=index;dst.flipped=flip;dst.shade=light;++dst.version;
}
}
