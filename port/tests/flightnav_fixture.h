#pragma once
#include "flight_fixture.h"
#include "../include/gpg/Geometry.h"

namespace flightnav {
using namespace flight;
using Byte=std::uint8_t;
using H=std::uint16_t;
using Vec=gpg::Vector3;
constexpr unsigned dim=64,area=dim*dim;
struct Pair { float x,z; };
struct Data : Trial {
    H heights[area]{};
    Byte region[area]{},cost[area]{};
    Pair pos{Random(12),Random(15)},goal{Random(13),Random(7)},face{Random(1),Random(1)};
    Pair previous{Random(11),Random(13)},slot{Random(5),Random(9)};
    Vec site{22.25f+float(Next()%20),Random(7),22.625f+float(Next()%20)};
    bool grouped=(i&2)!=0,manual=i%9==0,autoFacing=i&1,active=i%7<5;
    bool formation=i&4,placement=i&8,water=i%7!=0,check=i%11!=0;
    float level=2.5f;
    explicit Data(U i):Trial(i) {
        if (i%13==0) previous=goal=pos;
        for (U j=0;j<area;++j) {
            heights[j]=i%8==4?51:H(Next()%400);
            region[j]=i%4==0?255:i%4==1?7:Byte(Next()%5);
            cost[j]=i%6==0?255:i%6==1?254:i%6==2?Byte(13+Next()%232):Byte(Next()%23);
        }
        auto k=U(site.x)+dim*U(site.z);
        if (i%7<=4) heights[k]=320;
        if (i%13==0) cost[k]=10;
        if (i%17==0) cost[k]=11;
    }
};
inline void Print(Pair p) { Show(Bits(p.x));Show(Bits(p.z)); }
inline void Print(Vec p) { Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z)); }
template<class World> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    World world;
    for (U i=0;i<count;++i) {
        Data t(i);
        std::printf("%u ",i);
        world.Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace flightnav