#pragma once
#include <cstdint>
#include <vector>
#include "graphics/atlas.hpp"
#include "view.hpp"
using Pixel=std::uint32_t;
struct Sprite {
    int w{},h{};std::vector<Pixel> pixels;unsigned version{};
    int frame=-1,shade=-1;bool flipped{};
};
enum Part {Ground,Body,Face,Blink,Heart,Steam,Butterfly,Wing,Glint,Petal,Notice,Malt,Reading,TeaTable,Can,PlotA,PlotB,PlotC,PlotD,Berry,Fruit,CarrotArt,Hamper,Glow,Pane,Fly,Ring0,Ring1,Ring2,Ring3,SkyDisk,Drizzle,Dew,Grain,Plaything,Bite,BubbleArt,BoatArt,Cushion,SeasonBit,BookmarkArt,PinLight,Star,WindLine,Fish,FishTail,Bloom0,Bloom1,Bloom2,Bloom3,Bloom4,Bloom5,Bloom6,Bloom7,Bloom8,Bloom9,Bloom10,Bloom11,Bloom12,Bloom13,Bloom14,Bloom15,Stem,Shade,Twig0,Twig1,Twig2,Twig3,Leaf0,Leaf1,Leaf2,Windfall,WindfallShade,Sails,SnowFigure,Quills,Blossom,FireLight,Count};
struct Pose {Part part;int x,y;float alpha;};
struct Scene {
    double scale;
    Sprite sprites[Count];
    std::vector<Pose> poses;
    life::World world;
    std::vector<Pixel> base,previousLight,nextLight;
    double transition=-1;
    void blendLight(double t);
    int tone=-1;
    orchard::Atlas atlas;
    bool compact{};
    bool legacyCat{},customGround{};
    void prepare(const life::World&);
    explicit Scene(double scale,int zone=0,bool solo=false);
    void update(double seconds,double pet);
};
