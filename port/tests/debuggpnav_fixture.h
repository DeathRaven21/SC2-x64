#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace debuggpnav {
using U=std::uint32_t;
using B=std::uint8_t;
using Vec=gpg::Vector3;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Cell { std::int16_t x,z; };
struct Case {
    U n;
    bool enabled[7]{};                                                        // debug, cost, flow, IDs, HGrid, work, groups
    bool selected,grouped,leader,hasGoal,hasCost,hasGroupPath,hasAgentPath,flow,published;
    bool showUnit;
    B flags,placement,ignore,tag;
    float speed,maxSpeed,distance,water,depth,heading;
    Vec position,cursor;
    Cell requested,goal;
    B costs[64],arrows[64];
    explicit Case(U i) : n(i) {
        floats::Random rng{0x72dd50+i};
        U mask=i*73u+17u;
        for (U j=0;j<7;++j) enabled[j]=mask&(1u<<j);
        selected=i%13!=0;
        grouped=i%7!=0;
        leader=grouped && i%3!=0;
        hasGoal=i%4!=0;
        hasCost=i%11!=0;
        hasGroupPath=i%3!=1;
        hasAgentPath=i%5!=0;
        flow=i%6!=0;
        published=i%4!=0;
        showUnit=i%7==6;
        flags=B(i&1);
        placement=B((i>>1)&1);
        ignore=B((i>>2)&1);
        tag=B(i%9);
        speed=float(rng.Next()%34)*.125f;
        maxSpeed=.5f+float(i%6);
        distance=float(1+i%237);
        water=i%3 ? 15.f:22.f;
        depth=i%3 ? 120.f:550.f;
        heading=float(i%41)*.4f;
        position={1.5f+float(i%6),0,3.8f};
        cursor={rng.Value(),rng.Value(),rng.Value()};
        requested={3,4};
        goal=i%2==1 ? requested:Cell{5,7};
        for (auto& value:costs) value=B(255-rng.Next()%11);
        for (auto& value:arrows) value=B(rng.Next());
    }
    U Starts() const { return n%4; }
    bool HasGrid() const { return n%3!=0; }
    bool Slots() const { return n%5!=1; }
    bool PrevCell() const { return n%3==0; }
    bool HasGroupCell() const { return n%7!=2; }
    float Radius(U i) const { return i==0 ? 1.f:float(3+(n%8)); }
    template<class Map> void Terrain(Map& h) const {
        floats::Random random{0x73efca+n};
        for (int i=0;i<h.Width()*h.Height();++i)
            h.Data()[i]=std::uint16_t(10*128+random.Next()%1024);
        h.UpdateRanges({0,0,9,9});
    }
};
template<class Point>
void Label(Point p,const char* text,int height,U color) {
    floats::Print(p);
    std::printf("%d %08x %s\n",height,color,text);
}
template<class Line,class Quad> void Trace(const Line* lines,U nl,const Quad* quads,U nq) {
    static_assert(sizeof(Line)==32 && sizeof(Quad)==52);
    std::printf("%u %u\n",nl,nq);
    for (U i=0;i<nl;++i) floats::Print(lines[i]);
    std::puts("");
    for (U i=0;i<nq;++i) floats::Print(quads[i]);
    std::puts("");
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Init();
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        std::printf("case %u\n",i);
        Case c(i);
        Driver test(c);
        test.Draw();
        if (i%17==1) test.Draw();                                             // reused sim and bucket epochs
    }
    Driver::Finish();
    return 0;
}
} // namespace debuggpnav
