#pragma once
#include "scm_fixture.h"
#include <array>

namespace footplant {
using U=std::uint32_t;
using scmtest::Check;
using floats::Bits;
using floats::Print;
inline void Emit(U x) { std::printf("%x,",x); }
struct Data {
    U k;
    bool Flag(U i) const { return (k>>i)&1; }
    struct Point { float x,y,z; };
    struct Rotation { float w,x,y,z; };
    struct Pose { Rotation q;Point p; };
    Pose Local(U tick,U bone) const {
        float side=Flag(2) ? -.25f:.25f;
        float depth=Flag(3) ? -.5f:.5f;
        switch (bone) {
        case 0:return {Flag(4) ? Rotation{.5f,-.5f,.5f,.5f}:Rotation{1,0,0,0},
                      {1.5f,1.f+.25f*(tick%11),1.5f}};
        case 1:return {{1,0,0,0},{.125f,-.875f,-depth}};
        case 2:return {{1,0,0,0},{side,-1,depth}};
        default:return {{1,0,0,0},{-.125f,.125f,.0625f}};
        }
    }
    void Fill(std::uint16_t* heights) const {
        for (U i=0;i<25;++i) heights[i]=std::uint16_t((k*43+31*i)%326);
    }
    std::array<float,25> Platforms() const {
        return {-8,-8,2,-7,-8,3,-8,-7,1,-7,-7,4,
                0,0,.25f,3,0,.75f,0,3,1,3,3,1.25f,17};
    }
    Point Sample(U j) const {
        constexpr Point fixed[]={{.5f,0,.25f},{3.5f,0,3.25f},{1,0,3.5f},{-7,0,-7.5f}};
        return j<4?fixed[j]:Point{float((k+j)%11)*.375f,0,float((k+3*j)%17)*.25f};
    }
    Rotation Q(U j) const {
        return {j?.5f:0,j?.25f:0,j?float(k%8)*.125f:0,j?float(j)*-.25f:0};
    }
    Rotation Degenerate(U group) const {
        auto element=[&](U i) {
            U id=k*31+group*7+i;
            if (id%5==0 || (group==1 && k%3==0)) return .5f;
            return floats::FromBits((id&1?0x7fc00000u:0xffc00000u)|id);
        };
        return {element(0),element(1),element(2),element(3)};
    }
    const char* Start() const {
        switch (k%8) {
        case 0:return "m=CreateFootPlantController(unit,2,1,0)";
        case 1:return "m=CreateFootPlantController(unit,'joint_2',1,0,3)";
        case 2:return "m=CreateFootPlantController(unit,2,1,0,3,false,-.25)";
        case 3:return "m=CreateFootPlantController(unit,2,1,0,nil,true,0,true)";
        case 4:return "m=CreateFootPlantController(unit,2,1,0,3,true,'0.25',true,18,3)";
        case 5:return "m=CreateFootPlantController(unit,2,1,0,'missing',false,-2,true,45,2)";
        case 6:return "m=CreateFootPlantController(unit,2,1,0,3,false,-.25,true,0.5,1)";
        default:return "m=CreateFootPlantController(unit,2,1,0,nil,false,-1,true,90,.75)";
        }
    }
};
inline constexpr auto reject=R"lua(
assert(CreateFootPlantController(unit,2,1)==nil)
assert(CreateFootPlantController(unit,'missing',1,0)==nil)
assert(CreateFootPlantController(unit,2,-1,0)==nil)
)lua";
inline constexpr auto check=R"lua(
assert(getmetatable(m)==moho.FootPlantManipulator)
assert(moho.FootPlantManipulator[1]==moho.manipulator_methods)
)lua";
template<class T> int Cases(int argc,char** argv,const char* path) {
    T::Setup();
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(i*2+1));
        // Ensure a single parent chain for hip, knee, foot and alternate.
        auto* bones=scmtest::file.data()+scmtest::Get(scmtest::file.data()+8);
        for (U b=1;b<=3;++b) scmtest::Put(bones+108*b+96,b-1);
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
        for (U j=0;j<12;++j) test.Tick(j);
        test.Finish();
        std::puts("");
    }
    std::remove(path);
    T::Done();
    return 0;
}
} // namespace footplant
