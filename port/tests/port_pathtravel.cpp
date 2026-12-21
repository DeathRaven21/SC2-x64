#include "pathturn_native.h"
#include "pathtravel_fixture.h"
#include "gpg/Log.h"
#include "../src/moho/AiPathTravel.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"

namespace pathtravel {
using namespace Moho;
struct Warning : gpg::LogTarget {
    unsigned count=0;
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Require(category==1 && text=="Attempting to generate path spline for a dead unit!!!");
        ++count;
    }
};
struct Native : Body {
    Warning warnings;
    HeightMap terrain{256,256};
    STIMap map{terrain};
    Sim sim;
    CUnitMotion motion;
    Unit unit{&sim};
    CAiPathSpline path;
    gpg::BitArray2D ground{256,256},water{256,256};
    SpatialDB grid{256,256};
    BuildOccupancy world{map,ground,water,&grid};
    Native() {
        gpg::GetLogBuffer()->AddTarget(&warnings);
        sim.mMap=&map;
        sim.mOccupancy=&world;
        unit.mUnitMotion=&motion;
        unit.mVariable.mLayer=LAYER_Land;
        bp.mSizeX=1;bp.mSizeZ=2;
    }
    void Travel(const Sample& d) {
        Configure(unit,d);
        map.SetWater(d.wet,4.25f);
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        motion.mVelocity=d.velocity;
        bp.mPhysics.mBackUpDistance=d.backup;
        bp.mPhysics.mLayerChangeOffsetHeight=d.offset;
        std::memcpy(&bp.mFootprint,&d.footprint,sizeof(bp.mFootprint));
        unit.mVariable.mUnknown115=d.dead;
        warnings.count=0;
        d.Set(path);
        BuildTravelPath(path,unit,d.goal,EPathType(int(d.type)),d.restart);
        Require(warnings.count==unsigned(d.dead));
        Require(path.mPoints.size()==path.mUnknown244);
        Dump(path,path.mPoints.begin(),unsigned(path.mPoints.size()));
    }
    ~Native() { unit.mUnitMotion=nullptr; }
};
} // namespace pathtravel
int main(int argc,char** argv) { return pathtravel::Run<pathtravel::Native>(argc,argv); }