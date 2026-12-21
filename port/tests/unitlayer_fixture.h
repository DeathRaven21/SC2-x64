#pragma once
#include "buildcheck_fixture.h"
#include <limits>

namespace unitlayer {
using namespace placement;
struct Trial : buildcheck::Board {
    U categories,army;
    bool alt,mobileUnit;
    float height;
    explicit Trial(U i):Board(i) {
        categories=Next()&7;army=Next()%3;alt=Next()%2;
        mobileUnit=Next()%3;
        float h[]{0,-2,0.01f,std::numeric_limits<float>::infinity(),
                  std::numeric_limits<float>::quiet_NaN()};
        height=h[Next()%5];
        if (i%3) {
            active=true;
            water=i%7?3.f:2.f;
            center={float(Next()%15)+.5f,float(Next()%15)+.5f};
            primary.layers=std::uint8_t(Next()%32);
        }
    }
};
inline U Category(const char* name) {
    if (!std::strcmp(name,"EXPERIMENTAL")) return 0;
    if (!std::strcmp(name,"FERRYBEACON")) return 1;
    Check(!std::strcmp(name,"STRUCTURE"));return 2;
}
template<class Engine> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):4096;
    Engine e;
    for (U i=0;i<count;++i) {
        Trial b(i);
        e.Start(b);
        for (U layer:{0u,1u,2u,4u,8u,16u,127u}) {
            Vector3 p{b.center.x,float(i),b.center.z};
            U result=e.Resolve(p,layer);
            std::printf("%u,",result);
        }
        std::printf("%x\n",e.queries);
    }
    return 0;
}
} // namespace unitlayer
