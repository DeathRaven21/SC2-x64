#include "carrierpair_fixture.h"
#include "../src/moho/EntityAttach.h"
#include "../src/moho/UnitAttachment.h"
#include "../src/moho/RaisedPlatformIndex.h"
#include "../src/moho/UnitArchive.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitInitialization.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}
#include "../src/moho/SimArmy.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitNavigation.h"

namespace carrierpair {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    ScriptState vm;
    Army army;
    NavigationManager planner;
    RaisedPlatformIndex decks;
    SpatialDB grid{32,32};
    STIMap terrain{896,896};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"carrier",&spec},cargoBlueprint{"cargo",&spec};
    Native() {
        UNIT_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        auto& paths=planner.Paths();
        for (int layer=0;layer<6;++layer)
            std::memset(paths.CreateCosts(EPathMoveType(layer),896,896),1,896*896);
        paths.InitializeSolvers();
        terrain.FillHeights({0,0,896,896},base);
        map.platforms=&decks;
        sim.mMap=&terrain;
        sim.mOccupancy=&map;
        sim.mGroupPlanner=&planner;
        sim.mPathGrids=&paths.Grids();
        army.mVariable.mPersonality="ai";
        army.mConstant.mIndex=1;
        for (auto* unit:{&bp,&cargoBlueprint}) {
            unit->mSizeX=unit->mSizeZ=1;
            unit->mNavigation.mRadius=unit==&bp?7.5f:1.5f;
            unit->mNavigation.mRepulseRange=1.5f;
            unit->mNavigation.mMaxRepulseForce=3.f;
            unit->mPhysics.mMaxSpeed=3;
            unit->mPhysics.mTurnRate=270;
            unit->mPhysics.mMaxAcceleration=10;
            unit->mPhysics.mMaxBrake=10;
        }
        cargoBlueprint.mAir.mMaxAirspeed=15;
        cargoBlueprint.mAir.mTurnSpeed=1;
    }
    using Ptr=std::unique_ptr<Unit>;
    Ptr Make(U j,const Case& d) {
        auto p=std::make_unique<Unit>(sim,0x100);
        auto& u=*p;
        CountUnitInstance(u);
        InitializeUnitConstants(u.mUnitConstant);
        u.mConstant.mEntity={Id(j)};
        u.mConstant.mBlueprint=j?&cargoBlueprint:&bp;
        u.mArmy=&army;
        u.mUnknown1D8=j?COLLISIONTEST_None:COLLISIONTEST_Unit;
        u.mVariable.mLayer=j?ELayer(d.layer):LAYER_Water;
        u.mUnitVariable.mMovement=j?RULEUMT_Air:RULEUMT_Water;
        u.mUnknown9AF=bool(j);
        u.mVariable.mTransform28={{qw,0,qy,0},{x,base+(j?1.f:0.f),z}};
        auto& life=u.EnsureLifecycle();
        life.mUnitMotion=std::make_unique<CUnitMotion>();
        u.mUnitMotion=life.mUnitMotion.get();
        u.mUnitMotion->mUnit=&u;
        u.mUnitMotion->mUnknown90=true;
        if (j) {
            u.mUnitMotion->mState=MotionState::Attached;
            u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Attached;
        }
        return p;
    }
    void Finish(Ptr* units,U count,bool loaded) {
        for (U j=1;j<count;++j) Check(DetachEntity(*units[j],*units[0]));
        for (U j=count;j-->0;) {
            if (loaded) UnregisterUnitNavigation(*units[j]);
            units[j]->mArmy=nullptr;
            units[j].reset();
        }
    }
    void Save(FILE* file,U i) {
        Case d(i);
        Check(!ActiveUnitInstances());
        Ptr units[limit];
        for (U j=0;j<d.count;++j) units[j]=Make(j,d);
        for (U j=1;j<d.count;++j) {
            units[0]->mAttachedEntities.emplace_back(units[j].get());
            units[j]->mParent.Set(units[0].get());
            units[j]->mUnit77C.Set(units[0].get());
        }
        {
            BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            out.PreRegisterOwned(REF_MakeDynamic(&sim));
            out.PreRegisterOwned(REF_MakeDynamic(&bp));
            out.PreRegisterOwned(REF_MakeDynamic(&cargoBlueprint));
            out.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<d.count;++j) {
                RRef owner{};
                out.WritePointer(REF_MakeDynamic(units[d.Root(j)].get()),kTrackOwned,&owner);
            }
        }
        Finish(units,d.count,false);
    }
    void Load(FILE* file,U i) {
        Case d(i);
        Check(!ActiveUnitInstances());
        Ptr units[limit];
        {
            BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            in.PreRegister(REF_MakeDynamic(&sim));
            in.PreRegister(REF_MakeDynamic(&bp));
            in.PreRegister(REF_MakeDynamic(&cargoBlueprint));
            in.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<d.count;++j) {
                RRef owner{};
                auto* info=in.ReadPointer(&owner);
                Check(info && info->mObj && info->mType==RTYPE_Of<Unit>());
                info->mState=kTrackOwned;
                units[d.Root(j)].reset(static_cast<Unit*>(info->mObj));
            }
        }
        std::printf("case %u before",i);
        auto agents=[&] {
            for (U j=0;j<d.count;++j) {
                auto& u=*units[j];
                Check(u.GetId().value==Id(j) && u.mNavigationAgent && u.mUnitMotion);
                Check((u.mUnitMotion->mState==MotionState::Attached)==bool(j));
                Check(u.HasState(UNITSTATE_Attached)==bool(j) && u.mUnknown9AF==bool(j));
                Check(u.mVariable.mLayer==(j?ELayer(d.layer):LAYER_Water));
                Check(u.mUnitVariable.mMovement==(j?RULEUMT_Air:RULEUMT_Water));
                if (j) {
                    Check(u.mParent.Get()==units[0].get() && u.mUnit77C.Get()==units[0].get());
                    Check(units[0]->mAttachedEntities.at(j-1).Get()==&u);
                }
                auto& a=*u.mNavigationAgent;
                Agent(j,a.mUnknown28,a.mBucketId,Raw(a.mRadius),Raw(a.mPosition.x),Raw(a.mPosition.z),
                      Raw(a.mDirection.x),Raw(a.mDirection.z),Raw(a.mSteering.mSpeed),
                      Raw(a.mDisplacement.x),Raw(a.mDisplacement.z));
            }
        };
        agents();
        if (d.unregisterCargo)
            for (U j=1;j<d.count;++j) UnregisterUnitNavigation(*units[j]);
        planner.Tick(.1f);
        std::printf(" after");
        agents();
        std::puts("");
        auto& step=units[0]->mNavigationAgent->mDisplacement;
        StepCheck(d,Raw(step.x),Raw(step.z));
        Finish(units,d.count,true);
    }
};
} // namespace carrierpair
int main(int argc,char** argv) {
    return entityser::Run<carrierpair::Native>(argc>1?std::atoi(argv[1]):16);
}
