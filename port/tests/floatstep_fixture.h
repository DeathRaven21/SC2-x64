#pragma once
#include "float_fixture.h"

namespace floatstep {
template<class Exponential> int Run(int argc,char** argv,Exponential exp) {
    using namespace floats;
    float edge[]={0,-0.f,1,-1,0.6931471824645996f,-0.6931471824645996f,
                  0.3465735912322998f,-0.3465735912322998f,88,89,-88,-100,
                  709,710,-709,-745,-746,FromBits(1),FromBits(0x80000001)};
    Random rng{0x66dcb0};
    unsigned n=argc>1 ? std::atoi(argv[1]):8192;
    for (unsigned i=0;i<n;++i) {
        float v=i<sizeof(edge)/sizeof(float) ? edge[i]:rng.Value();
        if (i>=sizeof(edge)/sizeof(float)) {
            if (i%4==1) v*=.01f;
            if (i%4==2) v*=.125f;
            if (i%4==3) v*=.0000001f;
        }
        auto x=exp(v,false),y=exp(v,true);
        Print(v); Print(x); Print(y);
        std::putchar('\n');
    }
    return 0;
}
} // namespace floatstep