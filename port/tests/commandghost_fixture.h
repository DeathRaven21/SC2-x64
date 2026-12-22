#pragma once
#include "meshbind_fixture.h"

namespace commandghost {
using namespace scmtest;
struct Case {
    U tick=13*trial+4;
    U type=trial%9==1 ? 9u:trial%17==3?2u:10u;
    bool live=trial%13!=4,blueprint=trial%11!=2,mesh=trial%19!=5;
    float scale=(trial%33+1)*.125f,weight=float(1+trial%5);
    float initial[3]{15.3125f,float(trial%7),32.25f};
    float target[3]{float(trial%93),7.5f,2.875f};
    float drag[3]{23.75f,float(trial%13),20.625f};
    const char* Normal() const { return trial%3?"/normal.dds":""; }
};
inline void Actor(U tick,const float* scale,U color,U secondary) {
    std::printf(" actor %u %08x %08x ",tick,color,secondary);
    Words(scale,12);
}
inline void Position(const void* p) { std::printf(" pos "); Words(p,12); }
inline void Tile(U color) { std::printf(" tile %08x",color); }
inline void Material(const char* file,const char* prefix,const char* state,U mode,U ordinal) {
    std::printf(" material %s %s %s %u %u",file,prefix,state,mode,ordinal);
}
} // namespace commandghost
