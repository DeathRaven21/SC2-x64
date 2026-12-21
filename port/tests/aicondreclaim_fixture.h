#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace reclaim {
using U=std::uint32_t;
using Byte=std::uint8_t;
struct Point { float x,y,z; };
struct Box { Point low,high; };
constexpr U N=30,size=64;
inline U Mask(U j) { return j==0 ? 0x100u:0x200u; }
struct Trial {
    U n;
    const char* Name() const { return n%2 ? "INITIAL":"expansion"; }
    Point Base() const { return {float(7+n%49)+.5f,12.f,float(8+(n*9)%46)}; }
    float Radius() const {
        constexpr float radii[]{2,9.5f,31.f,50.f,100.f,0.f,12.f};
        return radii[(n/3)%7];
    }
    float Mass(U i) const {
        if (i<2) return 100.f;
        if (n%7==0) return 0.f;
        if (n%7==1) return -1.f;
        if (n%7==2) return i==2 ? 1.f:0.f;
        return (n+i)%6 ? -1.f:.25f;
    }
    Point Pos(U i) const {
        auto b=Base();
        if (i<2) return b;
        if (i==2) return {b.x+.75f*Radius(),b.y+500.f,b.z};
        return {float((5*i+n*3)%58+2)+.375f,8.f,float((i*23+n)%60+1)+.875f};
    }
    Box Bounds(U i) const {
        auto p=Pos(i);
        return {{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
    }
};

template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):384;
    Driver d;
    for (U i=0;i<n;++i) {
        Trial t{i};
        for (U j=0;j<N;++j) d.Update(j,t.Pos(j),t.Bounds(j),t.Mass(j));
        for (U z=0;z<size;++z) for (U x=0;x<size;++x) {
            d.land[z*size+x]=i%9==1 ? 0xff:Byte(x/9);
            d.water[z*size+x]=i%9==3 ? 0xff:Byte(z/11);
        }
        for (U mode=0;mode<4;++mode)
            std::putchar(d.CheckRule(t,mode) ? '1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace reclaim
