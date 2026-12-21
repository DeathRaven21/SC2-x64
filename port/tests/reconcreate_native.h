#pragma once
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/UnitMotion.h"
#include "reconcreate_fixture.h"
extern "C" {
#include <lua.h>
}

namespace reconcreate {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    CArmyImpl armies[2];
    CAiReconDBImpl recon[2];
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    EntityDB db;
    Spec spec;
    RUnitBlueprint bp{"test",&spec};
    CRandomStream random;
    Unit unit;
    CUnitMotion motion{unit};
    std::unique_ptr<SimSpawnService> spawn=std::make_unique<SimSpawnService>();
    explicit Native(Case c) : random(c.seed) {
        CScriptObject::Register(vm.Get());
        lua_settop(vm.Get(),0);
        Check(!vm.Run(script,"@blip"));
        sim.mLua=vm.Get();sim.mOccupancy=&map;
        sim.mArmies={armies,armies+1};
        sim.mEntities=&db;sim.mRandom=&random;sim.mSpawn=spawn.get();
        for (U i=0;i<2;++i) {
            armies[i].mSim=&sim;armies[i].mConstant.mIndex=i;
            recon[i].mArmy=&armies[i];recon[i].mSim=&sim;
        }
        unit.mArmy=&armies[1];unit.mSim=&sim;
        unit.mConstant.mBlueprint=&bp;
        unit.mUnitMotion=c.mobile?&motion:nullptr;
        bp.mIntel.mJamRadius={c.low,c.high};
        unit.mVariable.mLayer=ELayer(c.layer);
        unit.mVariable.mUnknown115=c.dead;
        unit.mVariable.mMesh=reinterpret_cast<RMeshBlueprint*>(&unit);
        auto token=std::make_shared<int>();
        unit.mVariable.mScmResource=std::shared_ptr<RScmResource>(token,reinterpret_cast<RScmResource*>(token.get()));
        if (c.animated) unit.mActor=std::make_unique<CAniActor>(std::make_shared<CAniPose>(),std::make_shared<CAniPose>());
        unit.mVariable.mTransform28.position=unit.mPendingCoords.position={12,0,19};
        unit.mSpatial=std::make_unique<EntitySpatialState>();
        for (U i=0;i<c.lightCount;++i) {
            DynamicLight light;
            light.handle=55+i;light.id=5+i;light.entity.value=0x1234;light.bone=int(i);
            unit.mSpatial->lights.push_back(light);
        }
    }
    void Shell() {
        {
            ReconBlip shell(sim);
            Print(shell.mConstant.mEntity.value);Print(ReconBlip::InstanceCount());
        }
        Print(ReconBlip::InstanceCount());
    }
    ReconBlip* Acquire(U index,bool fake) { return &recon[index].Acquire(unit,fake); }
    void Show(ReconBlip* b) {
        Check(db.Find(b->mConstant.mEntity)==b && b->mSource.Get()==&unit);
        Check(b->mConstant.mBlueprint==&bp && b->mArmy==&armies[1]);
        Print(b->mConstant.mEntity.value);Print(b->mUnknown1A0);Print(b->mSourceMobile);Print(b->IsFake());
        Print(b->mVariable.mScmResource?1:0);Print(b->mVariable.mMesh==unit.mVariable.mMesh);
        auto& poses=b->mUnitVariable.mPoses;
        Print(poses[0] && poses[0]==unit.mActor->mPrevious?2:0);
        Print(poses[1] && poses[1]==unit.mActor->mPose?3:0);
        Print(b->mVariable.mLayer);
        for (auto v:{b->mOffset,b->mVariable.mTransform28.position})
            for (int i=0;i<3;++i) Print(Bits(v[i]));
        Check(b->mPerArmy.size()==2);
        for (const auto& item:b->mPerArmy) Print(item.mVisible);
        for (const auto& light:b->mSpatial->lights) {
            Print(light.handle);Print(light.id);Print(light.entity.value);Print(U(light.bone));
        }
    }
    void Remove(ReconBlip* b,U index) {
        b->mPerArmy[index].mVisible=false;
        b->CheckForRemoval();
        Print(b->mUnknown1A1);Print(U(unit.mLifecycle->mReconBlips.size()));Print(U(sim.mDestroyed.size()));
    }
    void Counts() {
        Print(U(unit.mVariable.mScmResource.use_count()));
        Print(unit.mActor?U(unit.mActor->mPrevious.use_count()):1);
        Print(unit.mActor?U(unit.mActor->mPose.use_count()):1);
    }
    void Finish() {
        Print(ReconBlip::InstanceCount());
        Print(random.mTwister.mIndex);Print(random.mHasSpare);
        Print(U(sim.mNewLights.size()));
        Counts();
        Check(!vm.Run("assert(calls==3)","@finish"));
        spawn.reset();
        Check(sim.mDestroyed.empty() && unit.mLifecycle->mReconBlips.empty());
        Print(ReconBlip::InstanceCount());
        Counts();
        unit.mUnitMotion=nullptr;
    }
};
} // namespace reconcreate
