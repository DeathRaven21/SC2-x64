#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace meshsections {
using U=std::uint32_t;
constexpr U MaxSets=4,MaxParts=9,MaxItems=12;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
struct Case {
    U sets=1+(trial/3)%MaxSets;
    int requested=int((trial/7)%10)-3;
    U items=(trial*7)%(MaxItems+1);
    U step=(trial&8)?1:3+trial%7;
    U skin=1+(trial/11)%4;
    U lights=trial%3;
    bool animated=trial&1;
    bool shadow=trial&2;
    bool fog=trial&4;
    U type[2]={11u,trial%7?13u:11u};
    U Parts(U set) const { return (trial+5*set)%(MaxParts+1); }
    U Packed() const { return trial%17?items:0; }
};
struct Part {
    U id,firstIndex,indices,firstVertex,vertices,mode;
    bool blend,uv;
    Part(U set,U i)
        :id(set*MaxParts+i),firstIndex(31*i),indices(303+i*3),firstVertex(9*i),vertices(700+i),
         mode((id+trial)%5),blend((trial+3*id)%4==0),uv(((trial+id)/2)&1) {}
};
inline bool Ready(U id) {
    std::printf(" r%u",id);
    return (trial+id)%5!=0;
}
inline void Begin(U set,U count,U animated,U step) {
    std::printf(" b%u,%u,%u,%u",set,count,animated,step);
}
inline void Indices(U id) { std::printf(" i%u",id); }
inline void Pack(U count,U lights) { std::printf(" p%u,%u",count,lights); }
inline void Layout(U type) { std::printf(" l%u",type); }
inline void Apply(U id,U weights,U lights,U type,bool shadow,bool fog,bool depth) {
    std::printf(" a%u,%u,%u,%u,%u%u%u",id,weights,lights,type,shadow,fog,depth);
}
inline void Draw(U count,U animated,U first,U indices,U low,U vertices,U stream) {
    std::printf(" d%u,%u,%u,%u,%u,%u,%u",count,animated,first,indices,low,vertices,stream);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Driver{}.Test(Case{});
        std::putchar('\n');
    }
    return 0;
}
} // namespace meshsections
