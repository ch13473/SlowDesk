#include "model.hpp"
#include <cstdint>
#include <sstream>
#include <iterator>
#include <charconv>
namespace {
bool has(const auto& values,int n){
    return std::find(std::begin(values),std::end(values),n)!=std::end(values);
}
int fraction(int pos,int start,int span){
    if(span<=0)return 0;
    return int(std::round(10000.*std::clamp(pos-start,0,span)/span));
}
}
Geometry place(const Settings& s,Box b,int dpi){
    int width=std::max(1,b.right-b.left),height=std::max(1,b.bottom-b.top);
    Geometry g;
    double w=s.compactMode()?288.:480.,h=s.compactMode()?160.:360.;
    double factor=std::max(dpi,48)*s.zoom/9600.*(s.compactMode()?1.25:1.);
    g.scale=std::min({4.,s.immersive?4.:factor,width/w,height/h});
    g.w=std::max(1,g.px(w));g.h=std::max(1,g.px(h));
    if(s.immersive){
        g.x=b.left+(width-g.w)/2;g.y=b.top+(height-g.h)/2;
    }else if(s.corner){
        g.x=s.corner%2 ? b.left+g.px(10):b.right-g.w-g.px(10);
        g.y=s.corner<=2 ? b.top+g.px(3):b.bottom-g.h-g.px(3);
    }else{
        g.x=b.left+int(std::round((width-g.w)*(s.x/10000.)));
        g.y=b.top+int(std::round((height-g.h)*(s.y/10000.)));
    }
    g.x=fit(g.x,b.left,b.right,g.w);g.y=fit(g.y,b.top,b.bottom,g.h);
    return g;
}
void remember(Settings& s,Box b,Geometry g,int x,int y){
    s.corner=0;
    s.x=fraction(x,b.left,b.right-b.left-g.w);
    s.y=fraction(y,b.top,b.bottom-b.top-g.h);
}
bool valid(const Settings& s){
    return s.monitor>=0 && has(zooms,s.zoom) && s.corner>=0 && s.corner<=4 &&
        s.x>=0 && s.x<=10000 && s.y>=0 && s.y<=10000 &&
        has(idleRates,s.idle) && has(activeRates,s.active)&&s.pet>=0&&s.pet<4&&s.zone>=0&&s.zone<6&&s.form>=0&&s.form<=3;
}
static std::string encode(const Settings& s,unsigned version){
    std::ostringstream out;
    out<<"SlowDesk "<<version<<'\n'<<s.monitor<<' '<<s.zoom<<' '<<s.corner<<' '<<s.x<<' '<<s.y<<' '
        <<s.interactive<<' '<<s.idle<<' '<<s.active;
    if(version>=2)out<<' '<<s.zone<<' '<<s.pet<<' '<<s.quietView;
    if(version>=3)out<<' '<<s.eco;
    if(version>=4)out<<' '<<s.form<<' '<<s.restricted<<' '<<s.sense<<' '<<s.keepAudio<<' '<<s.invisible;
    out<<'\n';
    std::uint32_t hash=2166136261u;
    for(unsigned char c:out.str())hash=(hash^c)*16777619u;
    out<<hash<<'\n';
    return out.str();
}
std::string serialize(const Settings& s){return encode(s,4);}
Status parse(std::string_view bytes,Settings& result){
    if(bytes.size()>4096||!bytes.starts_with("SlowDesk "))return Status::invalid;
    unsigned version{};
    auto end=bytes.data()+bytes.size();
    auto [ptr,ec]=std::from_chars(bytes.data()+9,end,version);
    if(ec==std::errc::result_out_of_range)return Status::newer;
    if(ec!=std::errc()||ptr==end||(*ptr!='\n'&&*ptr!='\r'))return Status::invalid;
    if(version>4)return Status::newer;
    if(!version)return Status::invalid;
    Settings s;
    std::istringstream in{std::string(ptr+1,end)};
    if(!(in>>s.monitor>>s.zoom>>s.corner>>s.x>>s.y>>s.interactive>>s.idle>>s.active)
        ||(version>=2&&!(in>>s.zone>>s.pet>>s.quietView))
        ||(version>=3&&!(in>>s.eco))
        ||(version>=4&&!(in>>s.form>>s.restricted>>s.sense>>s.keepAudio>>s.invisible))||!valid(s)||encode(s,version)!=bytes)return Status::invalid;
    result=s;return Status::ok;
}
