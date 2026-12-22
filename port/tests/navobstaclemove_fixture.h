#pragma once
#include "path_search.h"
#include <initializer_list>
#include <vector>

namespace navobstaclemove {
using namespace pathsearch;
inline void Out(U x) { std::printf("%x,",x); }
struct Trial : Input {
    static constexpr U agents=5,routes=3;
    Cell points[agents],sources[agents],goals[routes];
    U flags[routes],handles,slotMask,published,group;
    std::vector<B> stamp;
    U dx,dz;
    explicit Trial(U i) : Input(i) {
        origin={};
        dx=i%27==0 ? 2:3+Next()%9;
        dz=i%29==0 ? 1:3+Next()%8;
        low=Point(2+Next()%6,2+Next()%5);
        high=Point(low.x+dx,low.z+dz);
        auto randomPoint=[&] { return Point(1+Next()%(width-2),1+Next()%(height-2)); };
        auto inside=[&] { return Point(low.x+Next()%dx,low.z+Next()%dz); };
        auto center=Point(low.x+dx/2,low.z+dz/2);
        points[0]=center;
        points[1]=low;
        points[2]=high;
        points[3]=Point(1,1);
        points[4]=randomPoint();
        for (auto& source:sources) source=Next()&1 ? randomPoint():inside();
        sources[3]=high;
        goals[0]=i%3==0?high:i%3==1?inside():center;
        goals[1]=Point(width-2,height-2);
        goals[2]=randomPoint();
        handles=Next();
        slotMask=Next();
        published=Next()%4;
        group=i%5!=0;
        for (auto& f:flags) f=Next()&0x65;
        flags[1]&=~0x40u;
        if (i&1) {
            stamp.resize(dx*dz);
            for (auto& c:stamp) c=Next()%4 ? B(Next()%3+253):0;
        }
    }
};
template<class T> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<cases;++i) {
        Trial d(i);
        std::printf("%u ",i);
        T world(d);
        world.Stamp(d);
        world.Output();
        world.Grow(d);
        std::puts("");
    }
    return 0;
}
} // namespace navobstaclemove
