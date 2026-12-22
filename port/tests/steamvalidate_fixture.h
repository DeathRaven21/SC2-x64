#pragma once
#include "steammatch_fixture.h"
#include <limits>

namespace steamvalidate {
using namespace steamowner;
struct Case : steammatch::Case {
    U state() const { return index%3?3:index/3%7; }
    U kind() const { return index%6==4?index/6%4:2; }
    U progress() const { return index%7==2?17:U((index/2)%10+3); }
    U action() const { return U(Key(17)); }
    U remote() const { return index/7%3; }
    float remoteRating() const {
        const float center=float(int(rating()));
        switch (index/11%7) {
        case 0: return center;
        case 1: return center+range();
        case 2: return center-range();
        case 3: return center+range()+8;
        case 4: return center-range()-8;
        case 5: return -18.5f;
        default: return std::numeric_limits<float>::quiet_NaN();
        }
    }
    static void Fail() { std::printf(" failjoin"); }
    static void Result(U accept,U validate,U remove,U state,U progress,U action) {
        std::printf(" end(%u.%u.%u.%u.%u.%u)",accept,validate,remove,state,progress,action);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{{i}}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Exercise();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamvalidate
