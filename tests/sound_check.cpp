// Uses the same mixer as the app. The test backend has no output device.
#include "audio/sound.hpp"
#include "audio/mixer.hpp"
#include <iostream>
#include <fstream>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
namespace fs=std::filesystem;
using namespace sound;
int main(){
    fs::path dir=L"out/v08/sound-test";
    fs::create_directories(dir);
    for(int p=1;p<=4;++p){
        Mixer music;
        Mix cfg;
        cfg.preset=p;cfg.track=p-1;cfg.volume[0]=75;
        std::string name=std::array<std::string,4>{"rain","coffee","forest","sea"}[p-1];
        fs::path path=dir.parent_path()/(name+".wav");
        std::ofstream out(path,std::ios::binary);
        auto word=[&](int v,int n=4){out.write((const char*)&v,n);};
        constexpr int frames=24*rate;
        out<<"RIFF";word(36+frames*4);out<<"WAVEfmt ";word(16);word(1,2);word(2,2);word(rate);word(rate*4);word(4,2);word(16,2);out<<"data";word(frames*4);
        int peak=0;double rms=0;
        for(int i=0;i<frames;){
            short pcm[chunk*2];
            int n=std::min(chunk,frames-i);music.render(pcm,n,cfg);
            for(int j=0;j<n*2;j++){
                pcm[j]=short(pcm[j]*std::min(1.,(frames-i-j/2)/double(rate*2)));
                peak=std::max(peak,std::abs((int)pcm[j]));rms+=pcm[j]*pcm[j];
            }
            out.write((const char*)pcm,n*4);i+=n;
        }
        out.close();
        std::cout<<name<<" 24s peak "<<peak<<" RMS "<<sqrt(rms/frames/2)<<"\n";
        assert(peak<30000&&peak>200);
        Wave wave;assert(wave.open(path));assert(wave.frames>0);
    }
    constexpr const char* cues[]={"","","","","","page","pour","crisp","biscuit","leaf","carrot","pond","bubble"};
    for(int action:{1,5,6,7,8,9,10,11,12}){
        Mix cfg;cfg.track=-1;cfg.volume.fill(0);
        cfg.volume[Master]=75;cfg.volume[action==1?Pet:Touch]=60;
        Mixer m;assert(m.field.ready());
        short warm[chunk*2];
        for(int i=0;i<35;++i)m.render(warm,chunk,cfg);
        m.signal(action);
        int peak=0;long long power=0;
        auto path=dir.parent_path()/(std::string(action==1?"purr":cues[action])+".pcm");
        std::ofstream raw(path,std::ios::binary);
        for(int i=0;i<140;i++){
            short frame[2*chunk];m.render(frame,chunk,cfg);
            raw.write(reinterpret_cast<char*>(frame),sizeof(frame));
            for(short sample:frame){peak=std::max(peak,std::abs(int(sample)));power+=int(sample)*sample;}
        }
        assert(peak>500&&peak<22000&&power>1500000);
        std::cout<<"cue "<<action<<" peak "<<peak<<" energy "<<power<<"\n";
    }
    std::ofstream(dir/"bad.wav")<<"RIFFbad";
    Wave bad;assert(!bad.open(dir/"bad.wav"));
    Engine e(dir,OutputMode::Offline);assert(e.status()==0);
    e.update(0,0,false,1,false);e.command(4011,nullptr);assert(e.status()==0);
    auto wait=[&](int target){for(int i=0;i<150&&e.status()!=target;i++)Sleep(10);assert(e.status()==target);};
    {
        e.command(4003,nullptr);wait(1);
        e.update(3,0,true,4,true);wait(2);
        e.update(2,1,false,0,false);wait(1);
        e.command(4004,nullptr);wait(0);
    }
    assert(!e.importWave(dir/"bad.wav"));
    for(int i=0;i<8;i++)assert(e.importWave(dir.parent_path()/"rain.wav"));
    assert(!e.importWave(dir.parent_path()/"sea.wav"));
    e.command(4003,nullptr);wait(1);Sleep(120);e.command(4004,nullptr);wait(0);
    fs::create_directories(dir/"future");
    auto path=dir/"future"/"sound.dat";
    std::ofstream(path)<<"SlowDeskSound 99";
    Engine newer(dir/"future",OutputMode::Offline);newer.command(4014,nullptr);
    std::string bytes;std::getline(std::ifstream(path),bytes);assert(bytes=="SlowDeskSound 99");
    std::cout<<"PASS invalid WAV, eight imports, ninth rejected and future settings protected\n";
    std::cout<<"PASS default mute, suppressed, pause and resume and WAV checks\n";
}
