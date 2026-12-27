#include "render.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <algorithm>
using namespace Gdiplus;
namespace {
using C=unsigned;
struct Art {
    Graphics& g;
    Color color(C c,int a=255){return Color((c&0xffffff)|(unsigned(a)<<24));}
    void oval(int x,int y,int rx,int ry,C c,int a=255){
        SolidBrush b(color(c,a));g.FillEllipse(&b,x-rx,y-ry,2*rx,2*ry);
    }
    void box(int x,int y,int w,int h,C c){SolidBrush b(color(c));g.FillRectangle(&b,x,y,w,h);}
    void line(int x,int y,int u,int v,C c,int w=2,int a=255){
        Pen p(color(c,a),float(w));p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawLine(&p,x,y,u,v);
    }
    void curve(int x,int y,int a,int b,int u,int v,int i,int j,C c,int w=2,int alpha=255){
        Pen p(color(c,alpha),float(w));p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);
        g.DrawBezier(&p,x,y,a,b,u,v,i,j);
    }
    void poly(C c,std::initializer_list<Point> pts){SolidBrush b(color(c));g.FillPolygon(&b,pts.begin(),int(pts.size()));}
    void face(bool eyes){
        poly(0x984729,{{5,24},{6,3},{21,12},{34,12},{48,3},{50,26}});
        poly(0xfa9b41,{{7,24},{8,6},{23,15},{34,15},{46,6},{48,24}});
        poly(0xfa9473,{{10,19},{10,10},{17,15}});poly(0xfa9473,{{39,15},{44,10},{45,19}});
        oval(27,26,24,17,0x983f29);oval(27,25,23,16,0xfaa042);
        for(int i=0;i<3;i++)line(20+i*7,11,21+i*6,15+(i==1)*3,0xba5828,3);
        oval(27,32,19,9,0xffedc7);oval(27,28,7,8,0xffedc7);
        for(int x:{16,38}){
            if(!eyes){oval(x,24,3,4,0x462e29);oval(x+1,23,1,1,0xfff3cb);}
            else curve(x-4,24,x-3,20,x+2,20,x+4,24,0x4f312c);
            oval(x,30,4,2,0xf88c76);
        }
        oval(27,29,2,2,0x71372b);
        curve(22,31,23,34,26,34,27,31,0x71372b,1);curve(27,31,28,34,32,34,33,31,0x71372b,1);
        for(int y:{29,32}){line(11,y,2,y+1,0x663628,1);line(43,y,53,y+1,0x663628,1);}
    }
};
}
namespace {
constexpr orchard::Clip maps[]={orchard::Orchard,orchard::Meadow,orchard::Forest,
                                orchard::Snow,orchard::Spring,orchard::Autumn};
}
Scene::Scene(double factor,int zone,bool solo):scale(factor),compact(solo){
    world.zone=zone;
    poses.reserve(120);
    // Keep a valid placeholder for the B renderer, without decoding the garden in pet mode.
    auto omit=[&](Part id){
        if(!compact)return false;
        switch(id){
        case Body:case Face:case Blink:case Butterfly:case Wing:case Glint:case Petal:
        case PlotA:case PlotB:case PlotC:case PlotD:case Can:case Berry:case Fruit:case CarrotArt:
        case Hamper:case Pane:case Fly:case Ring0:case Ring1:case Ring2:case Ring3:case SkyDisk:
        case Drizzle:case Dew:case Grain:case BubbleArt:case BoatArt:case SeasonBit:case BookmarkArt:
        case Twig0:case Twig1:case Twig2:case Twig3:case Leaf0:case Leaf1:case Leaf2:
        case Windfall:case WindfallShade:
        case Sails:case SnowFigure:case Quills:case Blossom:case FireLight:
        case PinLight:case WindLine:case Fish:case FishTail:
            sprites[id].w=sprites[id].h=1;sprites[id].pixels.resize(1);return true;
        default:return false;
        }
    };
    auto make=[&](Part id,int w,int h,auto fn){
        if(omit(id))return;
        auto &s=sprites[id];s.w=std::max(1,int(round(w*scale)));s.h=std::max(1,int(round(h*scale)));
        s.pixels.resize(size_t(s.w)*s.h);
        Bitmap bmp(s.w,s.h,s.w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(s.pixels.data()));
        Graphics g(&bmp);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform(float(scale),float(scale));
        Art art{g};fn(art);
        if(g.GetLastStatus()!=Ok)throw E_FAIL;
    };
    using namespace orchard;
    if(compact)make(Ground,288,160,[](Art&){});
    else atlas.load(sprites[Ground],maps[zone],0,scale);
    auto init=[&](Part slot,Clip clip){if(!omit(slot))atlas.load(sprites[slot],clip,0,scale);};
    init(Malt,Rest);init(Reading,Desk);init(TeaTable,China);init(Can,Handle);
    for(auto slot:{PlotA,PlotB,PlotC,PlotD})init(slot,BedArt);
    init(Berry,BerryArt);
    make(BookmarkArt,12,24,[](Art&a){
        a.poly(0x893935,{{1,1},{10,1},{10,23},{6,19},{1,23}});
        a.poly(0xd54a40,{{2,2},{9,2},{9,21},{6,17},{2,21}});
        a.oval(6,9,2,2,0xffdf89);
    });
    make(PinLight,10,14,[](Art&a){
        a.oval(5,7,4,6,0xb15c25);a.oval(5,7,3,5,0xffc75a);
        a.oval(5,6,2,3,0xfff9c7);
    });
    make(Star,14,14,[](Art&a){
        a.poly(0xfff2bd,{{7,0},{8,5},{13,7},{8,8},{7,14},{5,8},{1,7},{5,5}});
    });
    make(WindLine,76,24,[](Art&a){
        a.curve(1,18,27,19,51,0,64,6,0xfffce2,1,198);
        a.curve(64,6,73,9,65,16,61,12,0xfffce2,1,199);
        a.curve(25,18,36,18,43,12,52,12,0xfffce2,1,158);
    });
    for(auto slot:{Twig0,Twig1,Twig2,Twig3})init(slot,Sprig);
    for(auto slot:{Leaf0,Leaf1,Leaf2})init(slot,Drift);
    init(Sails,Rotor);init(SnowFigure,WinterGuest);init(Quills,Hedge);
    init(Blossom,Sakura);init(FireLight,GlowBug);
    init(Windfall,OrchardApple);init(WindfallShade,AppleShade);
    init(Fruit,Red);init(CarrotArt,Root);init(Hamper,Basket);init(Glow,Warmth);
    init(Pane,Lamp);init(Fly,Firefly);init(SkyDisk,Sun);
    for(auto slot:{Ring0,Ring1,Ring2,Ring3})init(slot,Rings);
    init(Drizzle,Stroke);init(Dew,Bead);init(Grain,Seed);
    make(Body,86,54,[](Art&a){
        a.curve(37,39,65,49,79,29,68,18,0x994927,12);a.curve(37,39,65,49,79,29,68,18,0xf79138,9);
        a.oval(68,18,5,6,0xffebc1);a.oval(36,29,24,21,0x993d27);a.oval(36,28,23,20,0xf09637);
        a.oval(32,32,15,17,0xffebc9);a.oval(23,46,9,5,0xfff1d6);a.oval(43,46,9,5,0xfff1d6);
        a.line(18,18,48,18,0xaf3831,5);a.oval(31,22,4,4,0xffc442);
    });
    make(Face,56,46,[](Art&a){a.face(false);});make(Blink,56,46,[](Art&a){a.face(true);});
    init(Plaything,Toy);init(Bite,Treat);init(BubbleArt,FloatBubble);init(BoatArt,Raft);init(Cushion,Pillow);init(SeasonBit,Flurry);
    make(Heart,22,22,[](Art&a){a.oval(7,7,5,5,0xe35442);a.oval(15,7,5,5,0xe35442);a.poly(0xe35442,{{2,8},{20,8},{11,19}});});
    make(Steam,16,27,[](Art&a){a.curve(6,25,18,14,-2,13,9,2,0xfff8df,3,208);});
    for(auto id:{Butterfly,Wing})make(id,24,20,[id](Art&a){
        for(int i:{-1,1}){
            a.oval(12+i*(id==Wing?2:5),7,id==Wing?2:5,6,0xfff4b4);
            a.oval(12+i*3,13,3,3,0xffc348);
        }a.line(12,7,12,14,0x773d2b,2);
    });
    make(Glint,25,5,[](Art&a){a.oval(12,2,11,1,0xffffde);});
    make(Petal,12,10,[](Art&a){a.line(3,3,9,6,0xffdb6e,4);});

    for(auto id:{Fish,FishTail})make(id,24,14,[id](Art&a){
        int y=id==Fish?3:7;
        a.poly(0xd96231,{{14,7},{22,y},{20,y+3},{22,y+6}});
        a.oval(10,8,8,4,0x335649,100);a.oval(9,7,8,3,0xffeabe);
        a.oval(6,6,4,3,0xe9662e);a.oval(13,8,2,2,0xf29140);
        a.oval(4,6,1,1,0x50392b);
    });
    make(Stem,66,38,[](Art&a){
        a.curve(32,35,32,21,36,18,31,1,0x508369,3);
        a.curve(30,29,25,17,15,18,10,14,0x88b37d,8);
        a.curve(34,24,41,15,48,16,53,7,0xa6c97a,7);
        a.curve(32,31,25,20,17,20,10,14,0xf6e1a8,1);
    });
    make(Shade,94,24,[](Art&a){
        for(int i=0;i<9;i++)a.oval(47,12,45-3*i,10-i,0x243226,12);
    });
    for(int i=0;i<16;i++)make(Part(Bloom0+i),104,104,[i](Art&a){
        auto& g=a.g;
        g.TranslateTransform(52,52);
        int r=18+2*i;
        a.oval(0,0,r+2,r+2,0xffefb4,38);
        Pen rim(a.color(0xfff2cd,162),1.f);g.DrawEllipse(&rim,-r,-r,r*2,r*2);
        g.RotateTransform(float(i));
        for(int j=0;j<12;++j){
            g.RotateTransform(30);
            if(j%2==0)a.oval(0,-r,2,2,0xffedb4);
            int h=6+i*2/3;
            a.oval(0,-h,4+i/3,h,0xffd8bb,201);
            a.oval(0,-h-2,3+i/4,h-2,0xfffaea,175);
        }
        a.oval(0,0,7,7,0xdc8042);a.oval(0,-1,6,6,0xffc14e);a.oval(-2,-3,2,2,0xffedb0);
    });
    make(Notice,336,38,[](Art&){});
}
void Scene::prepare(const life::World& v){
    if(!compact&&world.zone!=v.zone&&!customGround){
        // Reuse the current allocation for the next backdrop.
        atlas.load(sprites[Ground],maps[v.zone],0,scale);
        std::vector<Pixel>().swap(base);
        std::vector<Pixel>().swap(previousLight);
        std::vector<Pixel>().swap(nextLight);
        tone=-1;
    }
    int tint=compact?0:v.light+(v.rain?3:0);
    if(tint!=tone){
        auto& ground=sprites[Ground];
        if(tone!=-1){
            previousLight=ground.pixels;
            transition=-1;
        }
        if(tint||!base.empty()){
            if(base.empty())base=ground.pixels;
            for(size_t i=0;i<base.size();++i){
                auto pixel=base[i];
                unsigned a=pixel>>24,r=(pixel>>16)&255,g=(pixel>>8)&255,b=pixel&255;
                if(v.light==2){
                    const unsigned depth=unsigned(12*(i/ground.w)/ground.h);
                    r=(r*(23+depth)+a*5)/100;g=(g*(30+depth)+a*10)/100;b=(b*(41+depth)+a*27)/100;
                }
                if(v.light==1){r=(r*84+a*16)/100;g=(g*70+a*5)/100;b=(b*67+a*13)/100;}
                if(v.rain){r=r*84/100;g=g*93/100;b=(b*92+a*8)/100;}
                ground.pixels[i]=(a<<24)|(r<<16)|(g<<8)|b;
            }
            ++ground.version;
        }
        if(!previousLight.empty())nextLight=ground.pixels;
        if(!tint)std::vector<Pixel>().swap(base);
        tone=tint;
    }
    if(!v.label.empty()&&world.label!=v.label){
        auto& s=sprites[Notice];std::fill(s.pixels.begin(),s.pixels.end(),0);
        Bitmap bmp(s.w,s.h,s.w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(s.pixels.data()));
        Graphics g(&bmp);g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.ScaleTransform(float(scale),float(scale));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Art a{g};Font font(L"Microsoft YaHei UI",15.f,FontStyleBold,UnitPixel);
        StringFormat fmt;
        fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);
        RectF bounds{};
        g.MeasureString(v.label.c_str(),-1,&font,PointF(0,0),&bounds);
        int w=std::clamp(int(bounds.Width)+36,126,330),x=(336-w)/2;
        for(int j=0;j<2;j++){
            unsigned c=j?0xfff5d9:0x67462f;int y=j?1:3;
            a.box(x+16,y,w-32,32,c);a.oval(x+16,y+16,16,16,c);a.oval(x+w-16,y+16,16,16,c);
        }
        a.oval(x+15,17,4,4,0x699255);
        SolidBrush ink(a.color(0x563f2e));
        g.DrawString(v.label.c_str(),-1,&font,RectF(8.f,0.f,330.f,33.f),&fmt,&ink);
        ++s.version;
    }
    world=v;
}

// Only allocate a pair of additional layers during a change in weather or light.
void Scene::blendLight(double t){
    if(previousLight.empty())return;
    if(transition<0)transition=t;
    auto& ground=sprites[Ground];
    const double f=std::clamp((t-transition)/.94,0.,1.);
    if(f>=1){
        ground.pixels.swap(nextLight);
        std::vector<Pixel>().swap(previousLight);
        std::vector<Pixel>().swap(nextLight);
    }else{
        const unsigned k=unsigned(256*f*f*(3.-2.*f));
        auto mix=[k](Pixel a,Pixel b){
            constexpr Pixel mask=0xff00ff;
            return ((((a&mask)*(256-k)+(b&mask)*k)+0x800080)>>8)&mask;
        };
        for(size_t i=0;i<previousLight.size();i++){
            Pixel a=previousLight[i],b=nextLight[i];
            ground.pixels[i]=mix(a,b)|(mix(a>>8,b>>8)<<8);
        }
    }
    ++ground.version;
}
