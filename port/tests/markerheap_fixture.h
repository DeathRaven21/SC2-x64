#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace markerheap {
using U=std::uint32_t;
constexpr U limit=147;
struct Digest {
    U marker=0,node=0;
    void Marker(const char* name,float y) {
        marker=marker*257u+U(y);
        while (*name) marker=marker*31u+static_cast<unsigned char>(*name++);
    }
    void Node(U i) { node=node*257u+i; }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        U count=1+(i*97u%limit);
        U seed=i;
        auto draw=[&]() { return (seed=seed*1664525u+1013904223u)>>9; };
        for (U j=0;j<count;++j) {
            float x=float(draw()%13),z=float(draw()%19);
            float cost=i%7==1 ? 1.f:float(draw()%17);
            auto name=(j%3 ? "Marker_":"Path_graph_marker_record_")+std::to_string(j);
            host.Add(j,x,z,cost,name);
        }
        // Exhaust the partition budget immediately, after one partition or normally.
        U budget=i%3==0 ? 0 : i%3==1 ? 1 : count;
        Digest out;
        float x=float(draw()%7),z=float(draw()%5);
        host.Sort(out,count,budget,x,z);
        std::printf("%08x %08x\n",out.marker,out.node);
    }
    return 0;
}
} // namespace markerheap
