#pragma once
#include "damagearea_fixture.h"
#include "unitimpulse_fixture.h"

namespace force {
using namespace damagearea;
using impulse::Print;
constexpr U num=8;
constexpr char script[]=R"(
local function change(self,next,prev) result=result..'M'..self.id..'/'..prev..'>'..next..';' end
for i=0,7 do
    _G['u'..i]={id=i,OnLayerChange=change,OnMotionStateChange=change}
end
)";
// Use the fixture's single known category as a positive membership filter.
constexpr char category[]="NOSPLASHDAMAGE";
struct Trial : Scene {
    explicit Trial(U i) : Scene(i) {
        method=1;
        inner+=.25f;
        shapes[0]={origin,.125f};
        shapes[1]={{13,4,12},.75f};
        shapes[2]={{15,4,12},2.5f};
        shapes[3]={{11.5f,3,11.25f},.875f};
    }
    bool Dead(U j) const { return j==3 && (mask&0x1000); }
    bool Building(U j) const { return j==1 && (mask&0x2000); }
    bool Air(U j) const { return ((mask>>(j+16))&1)!=0; }
    bool HasMotion(U j) const { return j!=2 || (mask&0x4000); }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):1024;
    Driver driver;
    for (U i=0;i<count;++i) driver.Step(Trial(i));
    return 0;
}
} // namespace force