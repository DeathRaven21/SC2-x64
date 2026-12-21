#pragma once
#include "scm_fixture.h"
#include <algorithm>

namespace anicollision {
using U=std::uint32_t;
using scmtest::Check;
using floats::Bits;
inline void Emit(U value) { std::printf("%x,",value); }
struct Data {
    U k;
    bool Water() const { return k&1; }
    float Level() const { return float(k%5)*.5f; }
    bool Flag(U i) const { return (k>>i)&1; }
    struct Point { float x,y,z; };
    struct Rotation { float w,x,y,z; };
    Rotation Facing() const {
        constexpr Rotation values[]={{1,0,0,0},{0,0,1,0},{0,1,0,0},{.5f,.5f,-.5f,.5f}};
        return values[(k/2)%4];
    }
    Point Origin() const { return {float(k%4)*.5f,Flag(4)?.125f:0,.75f}; }
    Point Bone(U tick,U i) const {
        float heights[]={-1,0,.1f,.25f,1,3,-.125f};
        return {float((i+k)%7)*.25f,heights[(tick+i+k)%7],float((i*3+k)%8)*.25f};
    }
    void Fill(std::uint16_t* heights) const {
        for (U i=0;i<25;++i) heights[i]=std::uint16_t((k*43+31*i)%326);
    }
};
constexpr auto start=R"lua(
result=''
local function mark(tag,bone,x,y,z)
    result=result..tag..bone..'('..x..','..y..','..z..')'
end
function unit:OnAnimCollision(...) mark('c',...) end
function unit:OnAnimTerrainCollision(...) mark('t',...) end
function unit:OnNotAnimTerrainCollision(...) mark('n',...) end
detector=CreateCollisionDetector(unit)
assert(getmetatable(detector)==moho.CollisionManipulator)
assert(moho.CollisionManipulator[1]==moho.manipulator_methods)
detector:WatchBone(0)
detector:WatchBone(1)
detector:WatchBone('joint_2')
detector:WatchBone(-1)
detector:WatchBone('missing')
detector:WatchBone(nil)
)lua";
inline const char* Action(U tick) {
    switch (tick) {
    case 1:return "detector:Enable()";
    case 7:return "detector:Disable() detector:EnableTerrainCheck(true)";
    case 8:return "detector:Enable()";
    case 15:return "detector:Disable()";
    case 16:return "detector:Enable()";
    case 17:return "detector:EnableTerrainCheck(false)";
    case 20:return "detector:EnableTerrainCheck(0)";
    case 21:return "unit.OnAnimTerrainCollision=false unit.OnNotAnimTerrainCollision=nil";
    case 22:return "detector:EnableTerrainCheck()";
    default:return nullptr;
    }
}
template<class T> int Cases(int argc,char** argv,const char* path) {
    T::Setup();
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(i+1));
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
        for (U j=0;j<25;++j) test.Tick(j);
        test.Finish();
        std::puts("");
    }
    std::remove(path);
    T::Done();
    return 0;
}
} // namespace anicollision
