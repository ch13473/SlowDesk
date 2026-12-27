#pragma once
#include <windows.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace sound {
// Immutable mono PCM is mapped directly from the EXE. No allocation per frame.
// Loop overlap and filtering happen at build time, not on the playback thread.
struct Field {
    enum Id { Shower, Song, Stream, Surf, Rumble, Paper, Kettle, Crisp, Biscuit, Leaf, Carrot, Pond, Bubble, Count };
    struct Voice {
        const short* pcm{};
        unsigned size{},pos{},left{};
        float gain{};
        void bind(unsigned id){
            auto mod=GetModuleHandleW(nullptr);
            auto res=FindResourceW(mod,MAKEINTRESOURCEW(id),RT_RCDATA);
            if(!res)return;
            auto data=LoadResource(mod,res);if(!data)return;
            pcm=static_cast<const short*>(LockResource(data));
            size=SizeofResource(mod,res)/sizeof(short);
            if(!pcm||size<256)size=0;
        }
        void fire(unsigned limit=0){
            if(!size)return;
            if(!left){pos=0;gain=0;}
            left=limit?std::min(limit,size-pos):size-pos;
        }
        void add(float volume,float& l,float& r,bool loop=true){
            if(!size||(!loop&&!left))return;
            if(loop&&volume==0&&gain<.00001f){gain=0;return;}
            if(!loop){
                volume*=std::min(1.f,left/std::min(5200.f,.17f*size));
                --left;
            }
            gain+=(volume-gain)*(loop?.00013f:size<36'000?.005f:.0011f);
            if(gain<.00001f&&volume==0)return;
            const float amp=gain/32768.f;
            auto other=pos<103?size+pos-103:pos-103;
            float a=pcm[pos]*amp;
            float b=loop?pcm[other]*amp:a;
            l+=a;r+=.72f*a+.28f*b;
            if(++pos>=size)pos=0;
        }
    };
    std::array<Voice,Count> voices{};
    Field(){for(unsigned i=0;i<Count;i++)voices[i].bind(61+i);}
    bool ready()const{return std::all_of(voices.begin(),voices.end(),[](auto& v){return v.size>0;});}
    void start(int type){
        if(type==1)voices[Rumble].fire(24'000*4);
        if(type==5)voices[Paper].fire();
        if(type==6)voices[Kettle].fire();
        if(type>=7&&type<=12)voices[Crisp+type-7].fire();
    }
    void add(int scene,float rain,float birds,float stream,float pet,float touch,float& l,float& r){
        voices[Shower].add(rain,l,r);
        voices[Song].add(birds,l,r);
        voices[Stream].add(scene==3?0.f:stream,l,r);
        voices[Surf].add(scene==3?stream:0.f,l,r);
        voices[Rumble].add(pet,l,r,false);
        voices[Paper].add(touch,l,r,false);
        voices[Kettle].add(touch,l,r,false);
        for(unsigned id=Crisp;id<=Bubble;++id)if(voices[id].left)
            voices[id].add(touch,l,r,false);
    }
};
}
