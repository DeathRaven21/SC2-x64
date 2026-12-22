#pragma once
#include "influence_fixture.h"
#include <array>
#include <vector>
#include <string>

namespace markerpath {
using namespace influence;
constexpr U count=48;
inline std::string Name(U i) { return "node"+std::to_string(i+10); }
inline void Show(const Point& p) { influence::Show(Bits(p.x));influence::Show(Bits(p.y));influence::Show(Bits(p.z)); }

struct Query {
    bool byName,withThreat;
    std::string graph="LandGraph",from,to;
    Point start{},goal{};
    int type;
};
template<class Driver> int Cases(int n) {
    Driver d;
    U seed=0x912a80;
    auto next=[&] { seed=1664525*seed+1013904223;return seed; };
    for (int trial=0;trial<n;++trial) {
        U mode=(trial/2)%6;
        Query q;
        q.byName=trial&1;
        q.withThreat=trial&4;
        q.type=(trial&8)?7:4;
        float scale[]={10.f,0.f,-2.f,1.125f};
        d.Start(scale[trial/3%4]);
        for (int c=0;c<64;++c) {
            auto cell=d.ScoresAt(c,0);
            for (int i=0;i<10;++i) {
                cell.observed[i]=S((next()>>16)%200-32);
                cell.assigned[i]=S((next()>>16)%97-23);
            }
        }
        std::array<Point,count> points;
        for (U i=0;i<count;++i) {
            Point p{float(next()%976+24)*.25f,float(next()%512),float(next()%976+24)*.25f};
            float penalty=float(next()%79)*.125f;
            if (mode==2) {
                p.x=32.f*float(i%8)+4.f;p.z=32.f*float(i/8)+4.f;
                penalty=0;
            }
            if (mode==5 && i%2) p=points[i-1];
            std::vector<std::string> edges;
            if (mode==0 || mode==4) {
                if (i==0) for (U j=1;j<count;++j) edges.push_back(Name(j));
                else edges.push_back(Name(0));
            } else if (mode==2) {
                if (i+1<count) edges.push_back(Name(i+1));
                if (i+8<count) edges.push_back(Name(i+8));
            } else {
                edges.push_back(Name(count+2));
                if (mode!=1 || i+1!=count/2) edges.push_back(Name((i+1)%count));
                if (mode>=3) for (U k=0;k<5;++k) edges.push_back(Name(next()%count));
            }
            d.Add(i,p,edges,penalty);
            points[i]=p;
        }
        U a=mode<3?0:next()%count,b=mode<3?count-1:next()%count;
        if (trial%9==8) b=a;
        q.from=Name(a);q.to=Name(b);
        q.start=points[a];q.goal=points[b];
        if (trial%11==10) q.graph="SeaGraph";
        if (trial%13==12) q.from="missing";
        if (trial%17==16) q.to="missing";
        if (trial&8) q.start.z+=11.f;
        std::printf("%u ",trial);
        d.Run(q);
        if (trial%5==0) {
            constexpr U sizes[]{0,1,2,3,7,23,32,33,40,41,42,46,48,67};
            std::vector<Point> candidates;
            for (U j=0;j<sizes[(trial/5)%std::size(sizes)];++j) {
                auto p=points[(j*17+trial)%count];
                p.y=float(j+1);
                candidates.push_back(p);
            }
            if (trial%31==0) q.graph="absent_graph_with_a_heap_name";
            d.Order(q,candidates,false);
            if (candidates.size()>32) d.Order(q,candidates,true);
        }
        std::puts("");
    }
    return 0;
}
} // namespace markerpath
