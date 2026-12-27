#pragma once
#include "orchard.hpp"
#include <vector>
#include <cstdint>
struct Sprite;
namespace orchard {
class Atlas {
    void* codec{};
    const unsigned char* data{};
    unsigned bytes{};
    std::vector<std::uint32_t> scratch;
public:
    Atlas();
    Atlas(const Atlas&)=delete;
    Atlas& operator=(const Atlas&)=delete;
    ~Atlas();
    void load(Sprite&,Clip,int frame,double scale,bool flip=false,int light=0);
};
}
