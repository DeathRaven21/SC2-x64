#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace strategicmarker {
using U=std::uint32_t;
inline void Check(bool pass) { if (!pass) std::abort(); }
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
constexpr U units=7;
struct Rect { int left,right,top,bottom; };
struct Trial {
    U n;
    U Count() const { return n%8; }
    bool Hide() const { return (n&8)!=0; }
    bool Checked() const { return (n&16)!=0; }
    bool Pad() const { return (n&32)!=0; }
    bool Freeze() const { return (n&64)!=0; }
    bool Scale() const { return !(n&128); }
    bool Selected(U i) const { return ((n*19u>>(i+2))&1) || (n&256); }
    bool Building(U i) const { return ((n*71u>>(i+3))&7)==2; }
    bool Dead(U i) const { return ((n*179u>>(i+1))&7)==1; }
    bool Expire(U i) const { return i==0 && (n&512); }
    int State() const { return int((n/29)%3); }
    int Min() const { return 1+(n%3); }
    int Small() const { return 2+(n/5)%2; }
    int Large() const { return 4+(n/11)%2; }
    float X(U i) const { return (int((n+i*77)%241)-71)*.01f; }
    float Y(U i) const { return (int((n+i*35)%131)-69)*.024f; }
    float PointerX() const { return n&1024?22.75f:-79.5f; }
    float PointerY() const { return n&2048?19.5f:9.4f; }
    int Width() const { return 23+(n%16); }
    int Height() const { return 21+((n/7)%15); }
    Rect Box() const { return {4,4+Width(),9,9+Height()}; }
    Rect Label() const { return {9,Width()-1,12,Height()+7}; }
};
inline U draws=0,seed=0,polls=0,events=0;
inline U Draw() {
    ++draws;
    seed=seed*214013u+2531011u;
    return seed>>16&0x7fffu;
}
inline void RectInfo(Rect r) { std::printf(" %d,%d,%d,%d",r.left,r.right,r.top,r.bottom); }
inline void State(int x,int y,bool visible,bool hidden,int count,Rect box,Rect label,
                  bool a,bool b,bool checked,U alpha,const std::string& text) {
    std::printf(" | %d,%d %d%d%d%d%d %d %x %s",x,y,visible,hidden,a,b,checked,count,alpha,text.c_str());
    RectInfo(box);
    RectInfo(label);
    std::printf(" %u,%u,%u",draws,polls,events);
}

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::strtoul(argv[1],nullptr,10):4096;
    for (U i=0;i<n;++i) {
        draws=polls=events=0;
        seed=i;
        Host h(Trial{i});
        h.Refresh();
        h.Dump();
        h.Update();
        h.Dump();
        h.Revive();
        h.Update();
        h.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace strategicmarker
