#include "ai_brain_lua.h"
#include "aicondreclaim_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/Prop.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/STIMap.h"
#include <windows.h>

namespace reclaim {
using namespace aibrain64;
static gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    Catalog rules;
    ScriptState vm;
    CAiBrain brain;
    Sim sim;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishBase base;
    AiSkirmishConditionStatus status;
    SpatialDB db{size,size};
    STIMap terrain{size,size};
    gpg::BitArray2D mask{size,size};
    BuildOccupancy space{terrain,mask,mask,&db};
    Byte land[size*size]{},water[size*size]{};
    PathGrid grid[2]{{size,size,{},land},{size,size,{},water}};
    PathGrids paths;
    Entity decoy;
    Prop props[N];
    std::unique_ptr<SpatialEntry> entries[N];
    Native() {
        sim.mOccupancy=&space;
        sim.mPathGrids=&paths;
        paths.regions.resize(5);
        sim.mLua=vm.Get();
        brain.mSim=&sim;
        brain.mCommandSpending=&strategy;
        strategy.mBases={{"INITIAL",&base},{"expansion",&base}};
        for (U j=0;j<N;++j)
            entries[j]=std::make_unique<SpatialEntry>(db,Mask(j),j==1 ? &decoy:props+j);
        status.mType=status.mSpec.mConditionType=SKIRMISHCONDITION_ReclaimableMassAroundBase;
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    void Update(U j,Point p,Box b,float mass) {
        props[j].mReclaimMass=mass;
        entries[j]->Owner()->mVariable.mTransform28.position=Vec(p);
        entries[j]->Update({Vec(b.low),Vec(b.high)});
    }
    bool CheckRule(Trial t,U mode) {
        sim.mWaterChecks=(mode&1)!=0;
        paths.regions[1]=(mode&2) ? nullptr:grid;
        paths.regions[4]=(mode&2) ? nullptr:grid+1;
        base.mPosition=Vec(t.Base());
        base.mState->mRadius=t.Radius();
        status.mBase=base.mState->mName=t.Name();
        return status.Evaluate(brain,nullptr);
    }
};
} // namespace reclaim
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return reclaim::Cases<reclaim::Native>(argc,argv);
}
