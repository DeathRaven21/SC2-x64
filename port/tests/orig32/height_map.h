#pragma once
#include "orig32.h"
#include "../../include/gpg/Geometry.h"
#include "../../include/gpg/Rect.h"
#include <cstdlib>

namespace terrain32 {
using U=uint32_t;
struct HeightRange { uint16_t low,high; };
struct Level {
    HeightRange* ranges;
    int width,height;
    uint16_t* errors;
    int errorWidth,errorHeight;
};

struct Map {
    uint16_t* samples;
    int width,height;
    U proxy;
    Level *first,*last,*limit;

    Map(int x,int z) {
        Call(0x49dfa0,{},{P(this),U(x),U(z)});
    }
    ~Map() { Call(0x49e130,{0,0,0,0,P(this)}); }
    Map(const Map&)=delete;
    Map& operator=(const Map&)=delete;
    int LevelCount() const { return first ? int(last-first) : 0; }
    const Level& GetLevel(int lod) const { return first[lod-1]; }
    uint16_t* Data() { return samples; }
    int Width() const { return width; }
    int Height() const { return height; }
    HeightRange Range(int x,int z,int lod=0) const {
        HeightRange r{};
        Call(0x49db10,{0,U(lod),U(x)},{P(this),P(&r),U(z)});
        return r;
    }
    gpg::AxisAlignedBox Bounds(int x,int z,int lod=0) const {
        gpg::AxisAlignedBox box{};
        Call(0x49dd00,{U(z),0,0,0,U(lod)},{P(this),P(&box),U(x)});
        return box;
    }
    void UpdateRanges(gpg::Rect2i r) {
        Call(0x49eab0,{},{P(this),U(r.x0),U(r.y0),U(r.x1),U(r.y1)});
    }
    void Fill(gpg::Rect2i r,float value) {
        Call(0x49fc60,{P(&r),P(this)},{P(&value)});
    }
    void Copy(gpg::Rect2i r,const uint16_t* src,int stride) {
        Call(0x49fd40,{P(&r),0,P(this)},{P(src),U(stride)});
    }
};
static_assert(sizeof(Map)==0x1c && sizeof(Level)==0x18);
} // namespace terrain32
