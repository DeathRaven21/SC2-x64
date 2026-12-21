#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <initializer_list>

namespace intelhandle {
using U=std::uint32_t;
using Vec=gpg::Vector3;
using floats::Bits;
inline void Check(bool v) { if (!v) std::abort(); }
inline void Write(const void* p,unsigned n) { std::fwrite(p,1,n,stdout); }
template<class T> void Write(const T& v) { Write(&v,sizeof v); }
constexpr unsigned gridCount=14;
constexpr unsigned width=18,height=16;
inline U GridIndex(U army,U slot) { return army && slot>=5 ? 8+3*(army-1)+slot-5 : slot; }
struct Input {
    U radii[9]{};
    U flags,allies,tick;
    float delay;
    Vec pos;
    bool empty;
    Input(U i,floats::Random& r) {
        for (U j=1;j<9;++j) radii[j]=r.Next()%11;
        flags=i;allies=i%4<<1;
        tick=i%3 ? r.Next()%53 : 0x7ffffff9;
        delay=float(int(i%6)-2)*0.25f;
        pos={float(r.Next()%16),float(int(r.Next()%8)-4),float(r.Next()%14)};
        empty=i%11==0;
    }
};

template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random r{0x89dc50};
    for (U i=0;i<n;++i) {
        Input a(i,r);
        Test t(a);
        t.Trace();
        t.Add();
        t.Move(a.pos,a.tick);
        for (U j=0;j<14;++j) {
            t.Delay(j,a.delay);
            t.Enable(j);
            t.Enable(j);
        }
        t.Trace();
        t.Grids();
        auto p=a.pos;
        p.x+=0.125f;
        p.y+=0.125f;
        t.Move(p,a.tick+10);
        t.Trace();
        t.Move(p,a.tick+11);
        t.Trace();
        // At exactly the single-precision threshold, a one-unit radius
        // sensor must update rather than wait eleven ticks.
        t.SetRadius(1,1);
        t.Place({},a.tick+11);
        t.Move({floats::FromBits(Bits(0.333f)-1),0,0},a.tick+12);
        t.Trace();
        t.Move({0.333f,0,0},a.tick+12);
        t.Trace();
        for (U j=0;j<14;++j) {
            if ((i+j)%3==0) t.SetRadius(j,(i+j)%10);
            if (j>=9 && (i+j)%2) {
                t.Available(j,false);
                t.Disable(j);
                t.Available(j,true);
            }
        }
        t.Place({0,-0.f,p.z},a.tick+13);
        t.Place({-0.f,0,p.z},a.tick+14);
        t.Trace();
        t.Grids();
        for (U j=0;j<14;++j) {
            if ((j+i)%3) t.Create(j,(i+j)%13);
            if ((j+i)%2) t.Enable(j);
            if ((j+i)%5==0) { t.Disable(j); t.Disable(j); }
        }
        t.Move({p.x+4,p.y,p.z+1},a.tick+15);
        t.Trace();
        t.Grids();
        t.Handle(a.pos,a.tick);
        t.Trace();
        t.Destroy();
        t.Grids();
        t.Advance(16);
        t.Grids();
        std::putchar('\n');
    }
    return 0;
}
} // namespace intelhandle
