#pragma once
#include "scm_fixture.h"

namespace transport {
using U=std::uint32_t;
using scmtest::Check;
constexpr U children=4;
constexpr const char* categories[]={"AIRSTAGINGPLATFORM","PODSTAGINGPLATFORM","TELEPORTATION",
    "TELEPORTATIONTERMINUS","COMMAND","CANTRANSPORTCOMMANDER","TRANSPORTATION","UPGRADE"};
constexpr const char* types[]={"small","heavy cargo with a long key","missing","empty"};
inline void Show(U v) { std::printf("%x,",v); }
inline U Key(const char* name) {
    for (U i=0;i<8;++i) if (!std::strcmp(name,categories[i])) { Show(0xff00+i);return i; }
    std::abort();
}
struct Trial {
    U masks[8]{},stored=0,skip=0,motion=0,air=0,classes=0;
    int capacity,first,used,reserved;
    bool actor,occupied;
    struct Child { U type;int size;float time; } data[children]{};
    int preferred[children]{};
    bool single=false,mode=false;
    float point[2]{};
    U id[children]{19,3,22,7};
    explicit Trial(U seed) {
        floats::Random rng{seed+91827};
        actor=seed%5!=0;occupied=(seed/3)&1;
        masks[0]=(seed%4)==1;masks[1]=(seed%4)==2;
        masks[2]=(seed>>2)&1;masks[3]=(seed>>3)&1;
        masks[4]=rng.Next()%32;masks[5]=rng.Next()&1;
        masks[6]=rng.Next()%32;masks[7]=rng.Next()%32;
        stored=rng.Next()%16;skip=rng.Next()%16;
        motion=rng.Next()|rng.Next();air=rng.Next();classes=rng.Next();
        first=int(rng.Next()%5)-2;capacity=int(rng.Next()%8)-1;
        used=int(rng.Next()%5);reserved=int(rng.Next()%4);
        for (auto& c:data) c={rng.Next()%4,int(rng.Next()%4)-1,float(int(rng.Next()%3)-1)};
        for (auto& pick:preferred) pick=int(rng.Next()%6)-2;
        single=seed%4<2;mode=(seed&1)!=0;
        if (seed%8) for (auto& v:point) v=float(int(rng.Next()%512)-256)*.25f;
    }
};
template<class Engine> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    scmtest::Generate(14);
    Engine sim;
    for (U i=0;i<count;++i) {
        scmtest::trial=i;
        sim.Test(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace transport
