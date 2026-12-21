#include "pathturn_native.h"
#include "pathstop_fixture.h"
#include "../src/moho/AiPathStop.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"

namespace pathstop {
using namespace Moho;
struct Native : Body {
    HeightMap terrain{256,256};
    STIMap map{terrain};
    Sim sim;
    CUnitMotion motion;
    Unit unit{&sim};
    CAiPathSpline path;
    Native() {
        sim.mMap=&map;
        unit.mUnitMotion=&motion;
    }
    void Stop(const Sample& d) {
        Configure(unit,d);
        map.SetWater(d.wet,4.25f);
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        motion.mVelocity=d.velocity;
        path.mUnknown240=0x1234;
        BuildStopPath(path,unit,EPathType(int(d.type)));
        Require(path.mPoints.size()==path.mUnknown244);
        Dump(path,path.mPoints.begin(),unsigned(path.mPoints.size()));
    }
    ~Native() { unit.mUnitMotion=nullptr; }
};
} // namespace pathstop
int main(int argc,char** argv) { return pathstop::Run<pathstop::Native>(argc,argv); }