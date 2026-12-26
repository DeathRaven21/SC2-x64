#include "orig32.h"
#include "../simprecision_fixture.h"
#include <float.h>
#include <cmath>

namespace simprecision {
void Compare(const Case& c) {
    using floats::Bits;
    using floats::Print;
    unsigned stream[625]{};
    Call(0x411580,{c.seed,0,P(stream)});
    Print(CallF(0x50f390,{0,0,P(stream)},{Bits(c.a),Bits(c.b)}));
    struct Terrain { const std::uint16_t* data; int width,height; } h{c.heights,4,3};
    Print(CallF(0x4555e0,{0,P(&h)},{Bits(c.x),Bits(c.z)}));
    float v[3],w[3],q[4],turn[3]{};
    std::memcpy(v,c.vector,sizeof v);
    std::memcpy(w,c.vector,sizeof w);
    std::memcpy(q,c.rotation,sizeof q);
    Print(Call(0x50dcd0,{0,0,0,0,P(v)},{Bits(c.limit)})&255u);
    Print(v);
    Print(Call(0x725d00,{P(w)},{Bits(c.limit)})&255u);
    Print(w);
    Call(0x7bbeb0,{0,0,0,0,P(q)},{P(turn)});
    Print(turn);
    Call(0x51f1a0,{0,P(q)});
    Print(q);
    unsigned random[627]{};
    Call(0x411510,{c.seed,0,P(random)});
    for (int i=0;i<4;++i) Print(CallF(0x4118c0,{0,0,0,0,P(random)}));
    float redirected[3]{};
    Call(0x78ff60,{0,P(c.vector),P(c.rotation)},{P(redirected)});
    Print(redirected);
    Print(CallF(0x5436e0,{},{Bits(c.rotation[1])}));
    Call(0x541fd0,{P(c.vector),0,0,0,P(q)});
    Print(q);
    float constants[5]={0,-4.9f,0,.988f,0},high=-9,low=9;
    Print(Call(0x693520,{0,0,0,0,P(c.rotation),P(c.vector)},
               {P(constants),Bits(c.a),P(&high),P(&low)})&255u);
    Print(high);
    Print(low);
    Print(float(CallF(0x499490,{},{Bits(c.vector[0]),Bits(2.f)})));
    Print(float(CallF(0x499490,{},{Bits(c.a),Bits(-3.f)})));
    Print(float(CallF(0x499490,{},{Bits(.01f+std::abs(c.b)),Bits(c.rotation[1])})));
}
} // namespace simprecision

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    int count=argc>1 ? std::atoi(argv[1]) : 4096;
    _controlfp(_PC_53,_MCW_PC);
    simprecision::Run(count);
    _controlfp(_PC_24,_MCW_PC);
    simprecision::Run(count);
    _controlfp(_PC_53,_MCW_PC);
    return simprecision::Run(1);
}
