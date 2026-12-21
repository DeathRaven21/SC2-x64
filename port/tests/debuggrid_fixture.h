#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"

namespace debuggrid {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    unsigned n;
    int width,height;
    gpg::Vector4 scale{};
    gpg::Plane planes[6]{};
    unsigned count=0;
    explicit Case(unsigned index) : n(index) {
        const int sizes[]={2,4,8,16,32,64,128};
        width=sizes[n%7];
        height=sizes[(n/7+2*n)%7];
        if (n%23==0) width=height=64;
        if (n%31==0) width=128,height=32;
        if (n%41==0) height=1;
        const float limits[]={0,74.999f,75,75.001f,499.99f,500,500.01f,10000,0,0,0};
        scale.w=limits[n%11];
        if (n%11>=8) scale={.8f,.02f,2.5f,float(n%97)};
        if (n%5==0) return;
        planes[0]={{1,0,0},n%5==1 ? 0.f : width*.65f};
        planes[1]={{-1,0,0},-width*.1f};
        planes[2]={{0,0,1},height*.7f};
        planes[3]={{0,0,-1},-height*.25f};
        planes[4]={{0,1,0},120.f};
        planes[5]={{0,-1,0},-11.f};
        count=n%5==2 ? 1 : n%5==3 ? 4 : 6;
    }
    template<class Map> void Terrain(Map& map) const {
        floats::Random rng{0x730f90+n};
        for (int i=0;i<map.Width()*map.Height();++i) map.Data()[i]=std::uint16_t(rng.Next());
        map.UpdateRanges({-1,-3,width+2,height+4});
    }
    void Mask(U* words,U stride,unsigned which) const {
        for (int z=0;z<height;++z)
            for (int x=0;x<width;++x)
                if ((unsigned(x+z*13)+n*7+which*5)%17==0 || (x==width-1 && z==height-1))
                    words[z*stride+(x>>5)]|=1u<<(x&31);
    }
    bool Present(unsigned i) const { return i>=2 || (n&(1u<<i)); }
    int Step(unsigned i) const { return 1<<((n+i)%4); }
    template<class At>
    void Intel(unsigned i,int w,int h,At at) const {
        for (int z=0;z<h;++z)
            for (int x=0;x<w;++x)
                if ((unsigned(x+z*23)+i*7+n)%19==0 || (!x && !z) || (x==w-1 && z==h-1))
                    at(x,z)=(x+z)%2 ? 1 : -1;
    }
};
template<class Line,class Quad>
void Print(const Line* lines,unsigned nl,const Quad* quads,unsigned nq) {
    static_assert(sizeof(Line)==32 && sizeof(Quad)==52);
    std::printf("%u %u\n",nl,nq);
    for (unsigned i=0;i<nl;++i) floats::Print(lines[i]);
    std::puts("");
    for (unsigned i=0;i<nq;++i) floats::Print(quads[i]);
    std::puts("");
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Init();
    unsigned count=argc>1 ? std::atoi(argv[1]) : 256;
    for (unsigned i=0;i<count;++i) {
        Case test(i);
        Driver d(test);
        d.Draw(0);
        d.Draw(1);
    }
    Driver::Finish();
    return 0;
}
} // namespace debuggrid
