#pragma once
#include "float_fixture.h"
#include <vector>

namespace position {
using U=std::uint32_t;
using Byte=std::uint8_t;
using floats::Bits;
struct Point { float x,y,z; };
inline void Require(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"position %d\n",line);std::abort(); }
}
constexpr U width=32;
inline void Print(Point p) { std::printf(" %x.%x.%x",Bits(p.x),Bits(p.y),Bits(p.z)); }
inline void Grid(Byte* data) {
    for (U i=0;i<width*width;++i) data[i]=i%17==1 ? 0xff:(i%width)/8;
}
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    Driver d;
    floats::Random rng{0x856550};
    for (U i=0;i<count;++i) {
        d.Reset();
        Point origin{float(rng.Next()%35),-27.f,float(rng.Next()%35)};
        std::vector<Point> points;
        U n=i%127;
        for (U j=0;j<n;++j) {
            auto coord=[&]{ return float(int(rng.Next()%75)-4)*.5f; };
            Point p{coord(),float(j+1),coord()};
            if (j%6==0) p={origin.x+3.f,p.y,origin.z-4.f};
            if (j%7==1) p={origin.x-3.f,p.y,origin.z+4.f};
            if (i%11==0) p={origin.x,p.y,origin.z};
            points.push_back(p);
        }
        d.Set(points);
        d.Select();
        if (i%4) d.Sort(origin);
        d.ShowOrder();
        auto radius=i%2 ? 5.f:float(i%14);
        if (i%3) d.Within(origin,radius);
        if (i%5) d.Outside(origin,-radius);
        d.Select();
        d.Unrestricted(origin);
        constexpr int modes[]{1,5,7,4};
        d.Reachable(origin,modes[(i/3)%4]);
        d.Copies(origin);
        d.Select();
        d.Set({origin});
        d.Select();
        for (bool farthest:{false,true}) {
            d.Set(points);
            d.Order(origin,farthest,0);
            d.ShowOrder();
            if (n>32) {
                d.Set(points);
                d.Order(origin,farthest,1);
                d.ShowOrder();
                d.Set(points);
                d.Order(origin,farthest,2);
                d.ShowOrder();
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace position
