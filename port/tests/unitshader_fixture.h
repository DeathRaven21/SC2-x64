#pragma once
#include "unitmaterial_fixture.h"
#include <vector>

namespace unitmaterial {
using Pairs=std::vector<std::pair<std::string,std::string>>;
inline Pairs Defines() {
    Pairs d{{"AMBIENT_LIGHTING","1"},{"FOG","1"},{"NORMAL_MAP","1"}};
    if (serial&1) d.emplace_back("LEAF_SWAY","1");
    if (serial&2) d.emplace_back("WIND_SWAY","0");
    if (serial&4) d.emplace_back("ALPHA_TEST","0.25");
    if (serial&8) d.emplace_back("BUILD_OVERLAY","1");
    if (serial&16) d.emplace_back("wind_sway","1");
    if (serial&32) d.emplace_back("Alpha_Test","0.75");
    if (serial&64) d.emplace_back("Leaf_Sway","0");
    return d;
}
inline bool Texture(U slot) { return ((serial*1103515245u+12345)>>(slot+5))&1; }
inline U StageCount(U i) { return (serial+i)%3; }
inline U Stage(U i,U j) { return (i+3*j+serial)%16; }
inline void Resolve(U i) { Flags(11,i); }
inline void Bound(U texture,U stage) { Flags(12,texture,stage); }
inline void Sampler(U stage,U index) { Flags(13,stage,index); }
inline void Use(int p) { Flags(14,p); }
inline unsigned programs=0;
inline int Program(const char* file,const char* technique,const char* state,U type,U opt,U globals) {
    Field(file); Field(technique); Field(state); Flags(type,opt&255,globals&255);
    ++programs;
    return serial%19==0 && programs==2?-1:int(90+programs);
}
template<class Compile,class Apply>
void Exercise(Compile compile,Apply apply) {
    programs=0;
    unsigned skin=(serial>>1)%5,lights=(serial/5)%4,flags=1+(serial%12);
    Flags(15,compile(5,skin,lights,flags));
    for (unsigned i=0;i<7;++i) {
        bool fog=(serial+i)%3==2;
        bool depth=i>=3;
        if (i==4) fog=false;
        if (i==5) fog=true;
        unsigned shadow=(serial+i)%3;
        auto weights=i==2?((skin+2)%5):skin;
        apply(lights,weights,flags,shadow,fog,depth);
    }
}
} // namespace unitmaterial