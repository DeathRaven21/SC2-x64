#include "../src/moho/RaisedPlatformIndex.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "platformindex_fixture.h"
#include <windows.h>

namespace platformindex {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    STIMap map{64,64};
    gpg::BitArray2D ground{64,64},water{64,64};
    BuildOccupancy space{map,ground,water};
    Sim sim;
    Spec spec;
    RUnitBlueprint bp{"platform",&spec};
    Army armies[Count];
    RaisedPlatformIndex index;
    Agent agent;
    Unit units[Count+1];
    CUnitMotion motion{units[Count]};
    Native() {
        space.platforms=&index;
        sim.mOccupancy=&space;
        for (auto& u:units) {
            u.mSim=&sim;
            u.mConstant.mBlueprint=&bp;
            u.mUnitMotion=&motion;
        }
        agent.mPadding=42;
        bp.mPhysics.mRaisedPlatforms={1,2};
        Check(!RaisedPlatformIndex::RefreshBounds(units[0]));
    }
    void Add(U i,const Shape& b,bool active) {
        auto& u=units[i];
        u.mArmy=&armies[i];u.mArmy->mConstant.mIndex=b.army;
        u.mVariable.mTransform28.position={b.x,b.y,b.z};
        bp.mPhysics.mRaisedPlatforms.assign(b.v,b.v+(active ? 12:0));
        bool ok=index.Attach(u);
        Emit(ok);
        if (!ok) return;
        auto& data=*u.mRaisedPlatformData;
        Emit(data.entry->mIndexLevel|(U(data.entry->mBucketId)<<16));Emit(data.entry->mIndexMask);
        for (auto& v:{data.bounds.low,data.bounds.high}) {
            Emit(Bits(v.x));Emit(Bits(v.y));Emit(Bits(v.z));
        }
    }
    void Query(bool self,float x,float z,float r,U mask,bool live) {
        auto& u=units[self ? 0:Count];
        u.mNavigationAgent=live ? &agent:nullptr;
        agent.mRadius=r;agent.mPosition={x,0,z};agent.mIndexMask=mask;
        RefreshUnitPlatform(u);
        auto* owner=motion.mRaisedPlatform.Get();
        U selected=0;
        for (U i=0;i<Count;++i)
            if (owner==&units[i]) selected=i+1;
        Check(!owner || selected!=0);
        Emit(selected);
    }
    void Remove(U i) {
        for (int j=0;j<2;++j) Emit(index.Detach(units[i]));
    }
};
} // namespace platformindex

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return platformindex::Cases<platformindex::Native>(argc,argv);
}
