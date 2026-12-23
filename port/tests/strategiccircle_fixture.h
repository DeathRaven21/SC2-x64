#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace strategiccircle {
using U=std::uint32_t;
inline U state,draws;
inline void Check(bool pass) { if (!pass) std::abort(); }
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline U Draw() {
    ++draws;
    state=214013u*state+2531011u;
    return state>>16&0x7fffu;
}
template<class Point,class Test>
int Run(int argc,char** argv,Test test) {
    U count=argc>1?std::strtoul(argv[1],nullptr,10):4096;
    for (U n=0;n<count;++n) {
        std::vector<Point> points;
        state=n*54321u+879u;
        for (U i=0;i<n%37;++i) {
            float x=(int(Draw())-17284)*.077f,y=(int(Draw())-9204)*.047f;
            switch (n%9) {
            case 0: x=25;y=25;break;
            case 1: x=float(int(i)-10);y=1.25f*x+5;break;
            case 2: x*=.000004f;y*=.000004f;break;
            case 3: x=(i&1)?1920.f:-100.f;y=(i&2)?1080.f:-10.f;break;
            case 4: y=2*x+float(i)*.00005f;break;
            case 5: if (i%3) { x=points.back().x;y=points.back().y; }break;
            }
            points.push_back(Point{x,y});
        }
        draws=0;
        auto copy=points;
        auto result=test(points);
        Check(draws==(points.empty()?0:points.size()-1));
        if (!points.empty()) Check(!std::memcmp(copy.data(),points.data(),points.size()*sizeof(Point)));
        std::printf("%08x %08x %08x %u\n",Bits(result.center.x),Bits(result.center.y),Bits(result.radius),draws);
    }
    return 0;
}
} // namespace strategiccircle
