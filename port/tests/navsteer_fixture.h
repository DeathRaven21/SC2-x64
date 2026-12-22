#pragma once
#include "path_search.h"

namespace navsteer {
using namespace pathsearch;
inline void Log(U v) { std::printf(" %x",v); }
inline void Put(float f) { Log(Bits(f)); }
struct Data : Input {
    float x,z,heading,rate,speed,max,brake,radius,goal[2];
    U id;
    B flags21,flags40,flags54,flagsA0,placement,groupFlags;
    bool hasGroup,turn,leader,useSlot,grid;
    explicit Data(U i) : Input(i) {
        id=i*0x71059u;
        auto rnd=[this](){ return float(int(Next()%201)-100)*.0625f; };
        x=float(p.x)+.125f;z=float(p.z)+.625f;
        heading=rnd();rate=rnd();speed=i%2?0:rnd();
        max=rnd()+2.f;brake=i%3 ? rnd():0.f;
        radius=rnd();
        flags21=Next()%4==0;flags40=Next()%5==0;
        flags54=Next()%3==2;flagsA0=Next()%6==3;
        placement=B(Next());groupFlags=B(Next());
        hasGroup=Next()%5!=2;turn=Next()&1;leader=Next()%4==2;
        useSlot=Next()&1;grid=Next()%3!=2;
        goal[0]=x+rnd();goal[1]=z+rnd();
    }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for(U i=0;i<n;++i) {
        Data d(i);
        std::printf("%u",i);
        T t(d);
        t.Limit(d);
        if (i&1) t.SetGoal(d);
        if (i%4==0) t.Finish();
        if (i%4==1 || i%4==2) t.CheckDistance();
        t.Stop((i>>2)&1,(i>>3)&1);
        {
            Data moved(i);
            moved.origin={};
            moved.low=Point(3,4);
            moved.high=Point(i%13?19:5,i%17?17:6);
            moved.p=Point(3+moved.Next()%17,4+moved.Next()%14);
            moved.a=moved.p;
            moved.x=float(moved.p.x)+.125f;
            moved.z=float(moved.p.z)+.625f;
            T obstacle(moved);
            obstacle.Displace(moved,(i/3)&3);
        }
        if ((i&255)==0) {
            // A unit just beyond the left edge still has an in-bounds
            // linear sample at the end of the preceding row.
            d.grid=true;
            d.flags21=d.flagsA0=0;
            d.p=Point(d.origin.x-1,d.origin.z+3);
            d.x=float(d.p.x);d.z=float(d.p.z);
            std::memset(d.cost,0,sizeof d.cost);
            d.cost[3*width-1]=i&256 ? 254:0;
            T edge(d);
            edge.SetGoal(d);
        }
        std::puts("");
    }
    return 0;
}
} // namespace navsteer
