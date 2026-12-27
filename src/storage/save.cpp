#include "save.hpp"
#include "atomic.hpp"
#include <sstream>
#include <charconv>
namespace life {
namespace {
bool validGame(const Game& g){
    if(g.revision<1||g.revision>1000000000000LL||g.stamp<=0||g.stamp>253402300799LL)return false;
    for(auto b:g.beds){
        if(b.kind<0||b.kind>3||(!b.kind&&b.left)||b.left< -1||b.left>duration(b.kind))return false;
    }
    for(int n:g.stock)if(n<0||n>1000000000)return false;
    for(int n:g.habits)if(n<0||n>1000000000)return false;
    Seconds sum=0;
    for(int n:g.history){if(n<0||n>86400)return false;sum+=n;}
    return g.drink>=0&&g.drink<=3&&bool(g.drink)==bool(g.breakLeft)&&
        g.breakLeft>=0&&g.breakLeft<=(g.drink==1?180:g.drink==2?300:120)&&g.cups>=0&&g.cups<=1000000000&&
        g.reading>=0&&g.reading<86400&&g.total>=sum&&g.total<=1000000000000LL&&
        g.mask>=0&&g.mask<8&&period(g.minutes)&&g.weather>=0&&g.weather<=3&&g.favorite>=0&&g.favorite<=86400&&g.favorite<=g.total;
}
}
static std::string writeGame(const Game& g,unsigned version){
    std::ostringstream s;
    s<<"SlowDeskGarden "<<version<<'\n'<<g.revision<<' '<<g.stamp<<'\n';
    for(int i=0;i<(version==1?3:plots);i++)s<<g.beds[i].kind<<' '<<g.beds[i].left<<'\n';
    s<<g.stock[0]<<' '<<g.stock[1]<<' '<<g.drink<<' '<<g.breakLeft<<' '<<g.cups<<'\n';
    // A persisted reading session is always resumed explicitly.
    s<<g.reading<<' '<<g.total;
    for(auto n:g.history)s<<' '<<n;
    s<<'\n'<<g.mask<<' '<<g.minutes<<' '<<g.weather;
    for(auto n:g.habits)s<<' '<<n;
    s<<'\n';
    if(version==2)s<<g.stock[2]<<' '<<g.favorite<<'\n';
    std::uint32_t hash=2166136261u;
    for(unsigned char c:s.str())hash=(hash^c)*16777619u;
    s<<hash<<'\n';
    return s.str();
}
std::string encode(const Game& g){return writeGame(g,2);}
Status decode(const std::string& bytes,Game& result){
    constexpr std::string_view header="SlowDeskGarden ";
    if(bytes.size()>4096||!bytes.starts_with(header))return Status::invalid;
    unsigned version{};
    auto [ptr,ec]=std::from_chars(bytes.data()+header.size(),bytes.data()+bytes.size(),version);
    if(ec==std::errc::result_out_of_range||version>2)return Status::newer;
    if(ec!=std::errc()||version<1||ptr==bytes.data()+bytes.size()||*ptr!='\n')return Status::invalid;
    Game g;
    std::istringstream in(bytes.substr(header.size()+2));
    in>>g.revision>>g.stamp;
    for(int i=0;i<(version==1?3:plots);i++)in>>g.beds[i].kind>>g.beds[i].left;
    in>>g.stock[0]>>g.stock[1]>>g.drink>>g.breakLeft>>g.cups>>g.reading>>g.total;
    for(auto& n:g.history)in>>n;
    in>>g.mask>>g.minutes>>g.weather;
    for(auto& n:g.habits)in>>n;
    if(version==2)in>>g.stock[2]>>g.favorite;
    else if(g.weather>2||g.drink>2||g.minutes==10||g.minutes==30)return Status::invalid;
    else for(auto b:g.beds)if(b.kind>2)return Status::invalid;
    if(!in||!validGame(g)||writeGame(g,version)!=bytes)return Status::invalid;
    result=g;return Status::ok;
}
Game Save::open(Seconds utc) noexcept{
    Game g;
    try{
        std::filesystem::create_directories(root);
        if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
        original=localfile::read(root/"garden.dat");
        mirror=localfile::read(root/"garden.bak");
        Game other;
        auto a=original?decode(*original,g):Status::invalid;
        auto b=mirror?decode(*mirror,other):Status::invalid;
        if(a==Status::newer||b==Status::newer)throw E_FAIL;
        if(original||mirror){
            if(a!=Status::ok&&b!=Status::ok)throw E_FAIL;
            if(a==Status::ok&&b==Status::ok&&other.revision==g.revision&&original!=mirror)throw E_FAIL;
            if(other.revision>g.revision)g=other;
            recovered=original!=mirror;
        }
        revision=g.revision;
        opened=true;
        g.offline(utc);
    }catch(...){blocked=true;}
    return g;
}
bool Save::commit(Game& candidate,Seconds utc) noexcept{
    if(!opened||blocked||candidate.revision!=revision)return false;
    try{
        auto primary=root/"garden.dat",backup=root/"garden.bak";
        if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw E_ACCESSDENIED;
        localfile::File lock{CreateFileW((root/"garden.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
        if(lock.h==INVALID_HANDLE_VALUE)throw E_ACCESSDENIED;
        if(localfile::read(primary)!=original||localfile::read(backup)!=mirror)throw E_ACCESSDENIED;
        Game updated=candidate;
        ++updated.revision;updated.stamp=std::max(updated.stamp,utc);
        if(!validGame(updated))throw E_INVALIDARG;
        auto bytes=encode(updated);
        if(!localfile::replace(primary,bytes))throw E_FAIL;
        candidate=updated;
        revision=updated.revision;
        original=std::move(bytes);
        // The primary rename commits both the plot and inventory. A failed mirror
        // must never roll the running game back to its pre-commit state.
        try{
            degraded=!localfile::replace(backup,*original);
            if(!degraded)mirror=original;
        }catch(...){degraded=true;}
        return true;
    }catch(...){blocked=true;return false;}
}
}
