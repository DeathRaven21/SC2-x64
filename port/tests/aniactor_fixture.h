#pragma once
#include "scm_fixture.h"
#include <cstdio>

namespace actor {
using U=std::uint32_t;
using scmtest::Check;
constexpr const char* names[]{"ren_ShowSimSkeletons","ren_ShowSimBoneNames"};
constexpr U num=7;
inline void Emit(U x) { std::printf("%x,",x); }
struct Sample {
    U k;
    U seed=k*2654435761u;
    float scale=float(int(k%23)-7)*.375f;
    float world[7]{.5f,-.5f,.5f,.5f,-float(k),scale,1.f};
    bool First(U i) const { return (seed>>i)&1; }
    bool Enabled(U i) const { return (seed>>(i+12))&1; }
    int Priority(U i) const { return int((seed>>(i*3))%5)-2; }
    int Bone(U i,U j) const { return int((i*3+j+k)%9); }
    int Index() const { return int(seed%11); }
    const char* Pattern() const {
        const char* patterns[]{"joint_0","joint_?","joint_2","JOINT_3","joint_1*","joint_5","missing","*"};
        return patterns[(seed>>8)%8];
    }
};
template<class T> int Run(int argc,char** argv) {
    T::Setup();
    U n=argc>1?std::atoi(argv[1]):128;
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        scmtest::Generate((k+1)*7);
        T::Execute(k&1?"ren_ShowSimSkeletons true":"ren_ShowSimSkeletons false");
        T::Execute(k&2?"ren_ShowSimBoneNames true":"ren_ShowSimBoneNames false");
        T::Test(Sample{k});
        std::puts("");
    }
    T::Finish();
    return 0;
}
} // namespace actor
