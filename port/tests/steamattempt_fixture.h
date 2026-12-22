#pragma once
#include "steamcreate_fixture.h"
#include <limits>

namespace steamattempt {
using namespace steamowner;
struct Case : steamcreate::Case {
    bool ranked() const { return index%2; }
    float spread() const {
        const float values[]{-5,0,1,1.125f,4000,4999,5000,5001,
                             std::numeric_limits<float>::quiet_NaN(),range()};
        return values[(index/2)%10];
    }
    static void Status(U action,U progress,U state,float time,float range) {
        U a=0,b=0;
        std::memcpy(&a,&time,4);
        std::memcpy(&b,&range,4);
        std::printf(" status(%u.%u.%u.%x.%x)",action,progress,state,a,b);
    }
    static void Game(Id id,U host,U count) { std::printf(" game(%llx.%u.%u)",Wide(id),host,count); }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{{{i}}}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Exercise();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamattempt
