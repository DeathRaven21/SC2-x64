#pragma once
#include "simbeat_fixture.h"
#include "path_search.h"

namespace simnav {
using simbeat::U;
using simbeat::Show;
using simbeat::Check;
using pathsearch::Cell;
using pathsearch::Pack;
using pathsearch::Point;
using pathsearch::Bits;
constexpr U w=42,h=36;
struct Map {
    unsigned char costs[w*h]{};
    Cell start[3],goal[3];
    U count;
    explicit Map(U i) {
        floats::Random rng{0xb42330+7919*i};
        count=1+i%3;
        auto gap=5+rng.Next()%(h-10);
        for (U z=0;z<h;++z) for (U x=0;x<w;++x) {
            auto& c=costs[z*w+x];
            c=i%4==0 ? 1:i%4==1 ? 3:1+rng.Next()%7;
            if (!x || !z || x==w-1 || z==h-1) c=255;
            if (i%4>=2 && x==20 && (z+2<gap || z>gap+2)) c=254;
        }
        for (U j=0;j<count;++j) {
            start[j]=Point(3+rng.Next()%4,6+10*j);
            goal[j]=Point(34+rng.Next()%4,5+rng.Next()%25);
            if (i%7==0) goal[j]=goal[0];
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        simbeat::Trial trial(i);
        trial.flags=1;trial.tick=0;trial.armies=1;
        trial.dead=trial.retire=trial.changed=trial.destroyed=trial.listen=0;
        Map map(i);
        Driver world(trial,map);
        for (U j=0;j<map.count;++j) world.Issue(j,map.goal[j],i%3==0?4:1);
        for (U frame=0;frame<144;++frame) {
            std::printf("%u.%u ",i,frame);
            if (i%5==1 && frame==61) world.Issue(0,{5,26},1);
            world.Advance(1);
            std::putchar('/');
            for (U j=0;j<map.count;++j) world.Position(j);
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace simnav
