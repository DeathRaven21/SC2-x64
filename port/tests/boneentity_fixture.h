#pragma once
#include "scm_fixture.h"

namespace boneentity {
using U=std::uint32_t;
using scmtest::Check;
using floats::Bits;
using floats::Print;
inline void Emit(U value) { std::printf("%x,",value); }
struct Data {
    U k;
    bool Flag(U i) const { return (k>>i)&1; }
    struct Vector { float x,y,z; };
    struct Pose { float w,x,y,z;Vector p; };
    Pose Target(U j) const {
        Vector p{float((k+3*j)%11)-3,float(int(k%9)-int(j))*.5f,float(j%4)};
        if (j%3==0) return {1,0,0,0,p};
        if (j%3==1) return {.5f,-.5f,.5f,-.5f,p};
        return {0,1,0,0,p};
    }
    Vector Pivot(U j) const { return {float(k)*.125f,1,-float(j)*.5f}; }
    const char* Start() const {
        switch(k%6) {
        case 0:return "m=unit:AttachBoneToEntityBone(0,target,1,false)";
        case 1:return "m=unit:AttachBoneToEntityBone(1,target,'joint_2',true)";
        case 2:return "m=unit:AttachBoneToEntityBone('joint_2',target,'-2')";
        case 3:return "m=unit:AttachBoneToEntityBone('joint_3',target,nil,1)";
        case 4:return "m=unit:AttachBoneToEntityBone(1.9,target,-1,false)";
        default:return "m=unit:AttachBoneToEntityBone(2,target,'missing',true)";
        }
    }
};
inline constexpr auto check=R"lua(
assert(getmetatable(m)==moho.BoneEntityManipulator)
assert(moho.BoneEntityManipulator[1]==moho.manipulator_methods)
)lua";
inline const char* Change(U tick) {
    switch (tick) {
    case 1:return "assert(m:SetPivot(1,2,3)==m)";
    case 2:return "m:SetPivot('7.5',nil,false)";
    case 3:return "m:SetPivot()";
    default:return nullptr;
    }
}
template<class T> int Cases(int argc,char** argv,const char* path) {
    T::Setup();
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(2*i+1));
        Data d{i};
        T test(d);
        FILE* f=std::fopen(path,"w+b");Check(f);
        test.Save(f);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for(int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        test.Load(f);
        Check(std::ftell(f)==size);
        std::fclose(f);
        test.Create();
        for (U j=0;j<10;++j) test.Tick(j);
        test.Finish();
        std::puts("");
    }
    std::remove(path);
    T::Done();
    return 0;
}
} // namespace boneentity
