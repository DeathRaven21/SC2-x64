#pragma once
#include "ability_modifiers_fixture.h"
namespace abilityfx {
using modifiers::Show;
using modifiers::Check;
using modifiers::U;
using floats::Bits;
inline constexpr const char* labels[]={"beam","miss","weapons-long-label-test"};
inline constexpr const char* bones[]={"-2","test","unknown-bone-longer-than-twenty"};
inline constexpr const char* emitters[]={"one","long-name-for-a-test-emitter","two"};
struct Sample {
    U definitions,boneCount,emitterCount,army;
    bool attach,useOwner,save,owner;
    float scale;
    explicit Sample(U i,floats::Random& r) {
        definitions=i%4;boneCount=r.Next()%4;emitterCount=r.Next()%4;army=r.Next()%16;
        attach=i&4;useOwner=i&8;save=i&16;owner=i&32;
        float scales[]={0,1,-1,.25f,1.25f,1,2,floats::FromBits(0x7fc12345)};
        scale=scales[r.Next()%8];
    }
};
inline void Trace(bool attached,int bone,const char* emitter,int army,bool flag) {
    Show(attached);Show(U(bone));std::printf("<%s>",emitter);Show(U(army));Check(flag);
}
template<class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random r{0x6b2380};
    Driver d;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        d.Lookup(labels[i%3],(i%5)!=0);
        d.Run(Sample(i,r));
        std::puts("");
    }
    return 0;
}
} // namespace abilityfx
