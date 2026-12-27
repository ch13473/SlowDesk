#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include "field.hpp"

namespace sound {
constexpr int rate=24000,chunk=720,lanes=15,originals=8,maxTracks=16;
enum Channel {Master,Music,Nature,Rain,Wind,Water,Birds,Pet,Touch,Bell,White,Pink,Brown,Fire,Cafe};
struct Mix{
    int preset=1,track=0;
    std::array<int,lanes> volume{35,65,60,60,55,55,45,35,35,35,0,0,0,55,45};
};

// Only the explicitly selected RIFF file is read, two channels maximum.
// Never follow playlists, embedded metadata or external references.
struct Wave {
    std::ifstream file;
    unsigned hz{},channels{},frames{},read{},at{},end{};
    std::array<short,4096> cache{};
    double phase{};
    float a{},b{},c{},d{};
    bool open(const std::filesystem::path& path){
        if(file.is_open())file.close();
        file.clear();file.open(path,std::ios::binary|std::ios::ate);
        if(!file)return false;
        auto size=int64_t(file.tellg());
        if(size<44||size>2147483647)return false;
        file.seekg(0);
        auto get=[&](int n=4){
            uint32_t v{};file.read(reinterpret_cast<char*>(&v),n);return v;
        };
        if(get()!=0x46464952)return false;
        int64_t bound=int64_t(get())+8;
        if(bound>size||get()!=0x45564157)return false;
        bool fmt=false;
        for(int i=0;i<64&&file;++i){
            auto kind=get();int64_t len=get(),start=file.tellg();
            if(!file||start<0||start+len>bound)return false;
            if(kind==0x20746d66){
                if(len<16||get(2)!=1)return false;
                channels=get(2);hz=get();get();
                if((channels!=1&&channels!=2)||hz<8000||hz>96000||get(2)!=2*channels||get(2)!=16)return false;
                fmt=true;
            }else if(kind==0x61746164&&fmt){
                frames=unsigned(len/(channels*2));
                if(len%(channels*2)||frames<hz)return false;
                read=at=end=0;phase=0;
                sample(a,b);sample(c,d);
                return file.good();
            }
            file.seekg(start+len+(len&1));
        }
        return false;
    }
    void sample(float& l,float& r){
        if(at>=end){
            unsigned n=std::min(unsigned(cache.size())/channels,frames-read);
            if(!n){l=r=0;return;}
            file.read(reinterpret_cast<char*>(cache.data()),n*channels*2);
            if(!file){read=frames;l=r=0;return;}
            read+=n;at=0;end=n*channels;
        }
        l=cache[at++]/32768.f;r=channels==1?l:cache[at++]/32768.f;
    }
    void play(float& l,float& r){
        l=a+float(phase)*(c-a);r=b+float(phase)*(d-b);
        phase+=double(hz)/rate;
        while(phase>=1.){phase-=1.;a=c;b=d;sample(c,d);}
    }
};
struct Noise {
    uint32_t state;
    float low{},mid{},deep{},air{},last{},p1{},p2{},p3{};
    uint32_t bits(){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return state;
    }
    float next(){return (bits()>>8)*(2.f/16777216.f)-1.f;}
    float texture(const std::array<float,lanes>& gain,float wind,float tide,float fire,float cafe){
        float w=next();
        low+=.019f*(w-low);mid+=.164f*(w-mid);air+=.59f*(w-air);deep+=.0038f*(w-deep);
        p1=.99886f*p1+w*.0555179f;p2=.963f*p2+w*.2965164f;p3=.7616f*p3+w*.765428f;
        float pink=(p1+p2+p3+w*.43f)*.25f;
        float surf=(low-deep)*tide+(.12f*mid+.04f*air)*wind;
        float bed=gain[Rain]*(.013f*air+.03f*mid+.09f*low)+gain[Wind]*((low-deep)*wind+deep*.39f)
                 +gain[Water]*surf*.22f+gain[Fire]*fire*(low+.08f*air)+gain[Cafe]*cafe*(mid*.26f+low);
        float pet=low*gain[Pet];
        last=last*.9983f+.0017f*(bed+pet);
        return bed+pet-last+gain[White]*w*.09f+gain[Pink]*pink*.18f+gain[Brown]*deep*1.3f;
    }
};
struct Tone {
    float y{},x{},u{},v{},attack{},fade{},rel{},pan{},harmonic{},sweep{};
    int ttl{},total{};
    void strike(float freq,float amplitude,float life,float rise,float stereo,float overtone=0,float glide=0){
        float angle=6.2831853f*freq/rate;
        u=std::cos(angle);v=std::sin(angle);sweep=glide/(rate*life);
        x=amplitude;y=0;fade=1;pan=stereo;harmonic=overtone;
        attack=std::exp(-3.f/(rate*rise));rel=std::exp(-6.f/(rate*life));
        total=ttl=int(rate*life);
    }
    void add(float& left,float& right){
        if(!ttl)return;
        --ttl;
        float a=(y+harmonic*y*x)*(1-fade)*std::min(1.f,ttl*.002f);
        left+=a*(1-pan);right+=a*(1+pan);
        fade*=attack;
        float q=u*x-v*y;
        y=(u*y+v*x)*rel;x=q*rel;
        if(sweep!=0){float c=u;u-=sweep*v;v+=sweep*c;}
    }
};
struct Mixer {
    // Small bounded polyphonic bank, no allocation in the inner loop.
    std::array<Tone,24> keys{};
    std::array<Tone,5> effects{};
    std::array<float,lanes> gain{};
    std::array<Noise,2> noise{{{3619819231u},{76292172u}}};
    Noise random{2376219u};
    Wave wave;
    Field field;
    int keyIndex{},beat{},noteLeft{},lastTrack=-1,chirp{},drop{},pop{},rustle{};
    int petLeft{};
    uint64_t ticks{};
    float gust{},tide{},cafe{},fire{};
    static float hz(int midi){return 440.f*std::exp2((midi-69)/12.f);}
    void music(int song){
        // Eight original, related miniatures. Melodies use intervals within voiced
        // seventh and add-nine chords, leaving one or more beats of air per bar.
        constexpr int roots[][8]={
            {50,45,47,43,50,42,43,45},{48,45,41,43,40,45,41,43},
            {43,50,40,48,43,47,48,50},{41,48,50,46,45,50,46,48},
            {48,43,45,41,48,40,41,43},{50,47,43,45,42,47,43,45},
            {50,45,43,47,50,45,43,45},{43,40,48,50,43,47,48,43}};
        constexpr int minor[]={0b00100100,0b00110010,0b00100100,0b00110100,
                               0b00100100,0b00110010,0b00001000,0b00100010};
        constexpr int motifs[][8]={{4,-1,3,2,-1,3,-1,-1},{-1,3,-1,5,4,-1,2,-1},
            {2,-1,4,-1,5,3,-1,2},{-1,-1,4,-1,-1,-1,3,-1},
            {4,3,-1,2,3,-1,-1,-1},{-1,4,5,-1,4,-1,2,-1},
            {3,-1,5,4,-1,2,3,-1},{-1,4,-1,-1,3,-1,-1,-1}};
        constexpr int bpm[]={74,78,84,50,68,72,80,46};
        int style=song%4,bar=(beat/8)%8,k=beat%8,root=roots[song][bar];
        bool m=(minor[song]>>bar)&1;
        int chord[]={root,root+7,root+12,root+(m?15:16),root+19,root+26};
        float sustain=style==3?7.8f:style==2?2.1f:3.9f;
        float rise=style==3?.66f:style==2?.022f:.043f;
        auto note=[&](int midi,float amp,float pan,float length){
            float f=hz(midi);
            keys[keyIndex++%keys.size()].strike(f,amp,length,rise,pan,1.3f);
            keys[keyIndex++%keys.size()].strike(f*(style==3?1.003f:2.001f),amp*(style==3?.62f:.19f),.64f*length,rise,-pan);
        };
        if(k==0){
            note(root-12,.117f,-.07f,sustain*1.22f);
            note(chord[1],.073f,.18f,sustain);
            if(style==1||style==3)note(chord[3],.061f,-.12f,sustain);
        }
        if(k==4&&style!=3)note(chord[bar%2],.072f,.18f,sustain*.79f);
        int lead=motifs[song][k];
        if(lead>=0&&(beat<64||random.next()>-.72f)){
            if((bar==3||bar==7)&&lead>3)--lead;
            note(chord[lead],.098f+.013f*random.next(),random.next()*.27f,sustain*.87f);
        }
        if(style==1&&(k==0||k==4))keys[keyIndex++%keys.size()].strike(75,.074f,.34f,.021f,0,0,-.01f);
        noteLeft=int(rate*30.f/bpm[song]*(1+(style==1?(k%2?-.09f:.09f):random.next()*.019f)));
        ++beat;
    }
    void signal(int type){
        field.start(type);
        if(type==1&&!field.voices[Field::Rumble].size)petLeft=rate*2;
        if(type==2)effects[2].strike(810,.09f,.6f,.016f,.13f);
        if(type==3){
            effects[3].strike(523.25f,.138f,3.8f,.042f,.12f);
            effects[4].strike(784,.074f,4.4f,.08f,-.14f);
        }
        if(type==4)effects[2].strike(488,.067f,.43f,.009f,-.13f);
        if(type==5&&!field.voices[Field::Paper].size)rustle=rate/2;
    }
void render(short* dest,int count,const Mix& mix,float trackGain=1){
        // Row order follows 4011...4017 in the tray. Other never-muted
        // lanes (notably white/pink/brown) follow only explicit user levels.
        constexpr float scene[7][6]={
            {1,.14f,.25f,0,0,0},{.06f,0,0,0,0,1},{0,.8f,.58f,1,0,0},
            {0,.38f,1,0,0,0},{0,.4f,0,0,1,0},{.27f,.3f,0,.14f,0,0},{0,.72f,.18f,.73f,0,0}
        };
        int p=std::clamp(mix.preset,1,7)-1;
        if(mix.track!=lastTrack){beat=noteLeft=keyIndex=0;lastTrack=mix.track;keys={};}
        std::array<float,lanes> target{};
        for(int i=0;i<lanes;++i)target[i]=mix.volume[i]*.01f;
        for(int i=0;i<4;++i)target[Rain+i]*=scene[p][i]*target[Nature];
        target[Fire]*=scene[p][4]*target[Nature];
        target[Cafe]*=scene[p][5]*target[Nature];
        target[Music]*=trackGain;
        for(int i=0;i<count;++i){
            if((ticks&63)==0){
                float t=float(ticks%(uint64_t(rate)*3600))/rate;
                gust=.68f+.17f*std::sin(t*.61f)+.13f*std::sin(t*1.39f);
                tide=p==3?.78f+.43f*std::sin(t*.78f)+.17f*std::sin(t*1.31f):.82f+.12f*std::sin(t*2);
                fire=.67f+.13f*std::sin(t*2.14f);
                cafe=.62f+.12f*std::sin(t*.31f);
                for(int k=0;k<lanes;++k){
                    float speed=k==Master?.014f:k==Music?.04f:.006f;
                    gain[k]+=(target[k]-gain[k])*speed;
                }
            }
            float l=0,r=0;
            if(mix.track>=0&&mix.track<originals){
                if(--noteLeft<=0)music(mix.track);
                for(auto& key:keys)if(key.ttl)key.add(l,r);
            }else if(mix.track>=originals&&wave.file.is_open()){
                wave.play(l,r);l*=.195f;r*=.195f;
            }
            l*=gain[Music];r*=gain[Music];
            float eL=0,eR=0;
            if(!field.voices[Field::Song].size&&--chirp<=0){
                chirp=int(rate*(6.7f+4.8f*random.next()));
                float base=p==5?2380.f:1320.f;
                effects[0].strike(base+random.next()*210,.054f,.52f,.065f,.46f*random.next(),0,.103f);
            }
            if(--drop<=0){
                drop=int(rate*(1.2f+random.next()*1.01f));
                effects[1].strike(385+random.next()*123,.049f,.29f,.012f,.53f*random.next(),0,.096f);
            }
            if(--pop<=0)pop=int(rate*(.77f+random.next()*.72f));
            float crack=pop<450?float(pop)/450*.095f:0.f;
            if(p==1&&pop==100&&gain[Cafe]>.02f&&random.next()>.67f)
                effects[1].strike(817+random.next()*58,.068f,.37f,.011f,.4f,0,.002f);
            float pet=0;
            if(petLeft>0){
                --petLeft;
                float t=petLeft/float(rate);
                pet=std::sin(6.28318f*49*t)*std::sin(3.14159f*.5f*t)*.11f;
            }
            float touch=rustle>0?.029f*random.next()*std::sin(3.14159f*2*rustle--/rate):0.f;
            for(int k=0;k<5;++k){
                float level=k==0?gain[Birds]:k==1?(p==1?gain[Cafe]:gain[Water]+.28f*gain[Rain]):
                            k==2?gain[Touch]:gain[Bell];
                float a=0,b=0;effects[k].add(a,b);eL+=level*a;eR+=level*b;
            }
            // Use independent slow envelopes so the field recordings breathe with the scene.
            field.add(p,gain[Rain]*(.81f+.28f*gust),gain[Birds]*(1.24f-.39f*gust),gain[Water]*(.76f+.27f*tide),gain[Pet],gain[Touch],l,r);
            float petLevel=gain[Pet];
            gain[Pet]=petLevel*std::abs(pet)*6;
            float sharedTexture=pet*petLevel+crack*gain[Fire]*random.next()+touch*gain[Touch];
            float a=noise[0].texture(gain,gust,tide,fire,cafe);
            float b=noise[1].texture(gain,gust,tide,fire,cafe);
            gain[Pet]=petLevel;
            l+=a*.84f+b*.16f+sharedTexture+eL;
            r+=b*.84f+a*.16f+sharedTexture+eR;
            auto convert=[&](float x){
                x=x*gain[Master]*1.55f;
                return short(26000*x/(1+std::abs(x)));
            };
            *dest++=convert(l);*dest++=convert(r);++ticks;
        }
    }
};
}
