#pragma once
#include "meshmotion_fixture.h"
#include "sca_fixture.h"

namespace diagnostics {
using namespace scmtest;
using meshmotion::Sample;
using floats::Bits;
inline const char* Name(U i) {
    static constexpr const char* names[]={"run.sca","C:\\units\\walk.sca","/units/nested.swivel.sca",
                                          "x\\arm\\long animation name.sca"};
    return names[(i+trial)%4];
}
inline int Id(U i) { return int(i*41+trial%7)-5; }
inline float Weight(U i) { return (int(i)+1-int(trial%4))*.25f; }
inline float Time(U i) { return float(int(i*19+trial%47)-12)/16; }
inline bool Names() { return trial%3!=2; }
inline bool Frozen() { return trial%8==3; }
inline bool Animated() { return trial%5!=4; }
inline unsigned Count() { return trial%17==4 ? 0 : trial%7==1 ? 3 : 1; }
inline void Label(const void* pos,const char* s,int height,unsigned color) {
    Words(pos,12);
    std::printf(" %s/%d/%08x ",s,height,color);
}
inline void Lines(const void* data,unsigned count) {
    std::printf("l%u ",count);
    Words(data,count*32);
}
} // namespace diagnostics
