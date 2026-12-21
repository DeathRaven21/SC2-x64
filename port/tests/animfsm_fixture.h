#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace animfsm {
using U=std::uint32_t;
constexpr int count=7;
constexpr int parent[]{-1,0,0,2,2,4,2};
constexpr const char* names[]{"Ground","Idle","Locomotion","Walk","Air","Fly","Run"};
struct Edge { const char* event; int target; };
inline std::vector<Edge> Edges(int i) {
    if (i==0) return {{"Fly",5},{"Stop",1},{"Walk",3},{"AnimEnd",1},{"Run",6},{"Run",5}};
    if (i==2) return {{"Idle",1},{"Fast",6}};
    if (i==3) return {{"AnimEnd",6},{"Step",3}};
    if (i==5) return {{"Fly",5},{"AnimEnd",3}};
    if (i==4) return {{"Land",1}};
    return {};
}
inline int Type(U trial,int i) { return int((trial+i*7)%5)%3; }
inline int Flags(U trial,int i) { return int((trial*11+i*3)&15); }
inline int Start(U trial) { constexpr int start[]{1,3,5,6};return start[trial&3]; }

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        Driver d(i);
        d.Trace();
        auto send=[&](const char* name,int serial=-1,const char* detail=nullptr,int value=-1) {
            std::printf(" %u:",unsigned(d.Send(name,serial,detail,value)));
            d.Trace();
        };
        send("Missing");
        send("AnimEnd",41);
        send("AnimEnd",42);
        for (int j=0;j<13;++j)
            send("SetStartFrame",-1,names[(j+i)%count],int(i)+j);
        d.TrimOverrides();
        send("SetStartFrame",-1,"Idle",-3);
        send("SetPaused",-1,"true");
        send("SetLooping",-1,"True");
        send("Land");
        send("Walk");
        send("Step");
        send("Run");
        send("SetPaused",0,"false",1);
        send("SetLooping",0,"true",1);
        send("Fast");
        send("Fly");
        send("Land");
        send("Walk");
        send("Idle");
        send("Walk");
        send("Stop");
        send("Run");
        send("walk");
        send("SetStartFrame",0,"Run",50);
        std::puts("");
    }
    return 0;
}
} // namespace animfsm
