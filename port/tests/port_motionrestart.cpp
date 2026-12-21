#include "motionrestart_fixture.h"
#include "../src/moho/UnitArchive.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitInitialization.h"
#include "../src/moho/UnitLifecycle.h"
#include "gpg/Archive.h"

#include "../src/moho/SimArmy.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/UnitNavigation.h"

namespace motionrestart {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Army army;
    NavigationManager planner;
    SpatialDB grid{32,32};
    STIMap terrain{768,512};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"test-unit",&spec};
    Native() {
        UNIT_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        auto& paths=planner.Paths();
        std::memset(paths.CreateCosts(EPathMoveType(0),768,512),1,512*768);
        paths.InitializeSolvers();
        sim.mMap=&terrain;
        sim.mOccupancy=&map;
        sim.mGroupPlanner=&planner;
        sim.mPathGrids=&paths.Grids();
        army.mVariable.mPersonality="ai";
        army.mConstant.mIndex=1;
        bp.mNavigation.mRadius=1.1f;
        bp.mNavigation.mRepulseRange=1.5f;
        bp.mNavigation.mMaxRepulseForce=3;
        bp.mPhysics.mMaxSpeed=4;
        bp.mPhysics.mRotateOnSpot=false;
        bp.mPhysics.mTurnRate=270;
        bp.mPhysics.mMaxAcceleration=10;
        bp.mPhysics.mMaxBrake=10;
    }
    using Ptr=std::unique_ptr<Unit>;
    Ptr Make(U i) {
        Sample d(i);
        auto result=std::make_unique<Unit>(sim,0x100);
        Unit& u=*result;
        CountUnitInstance(u);
        InitializeUnitConstants(u.mUnitConstant);
        u.mConstant.mEntity={d.id};
        u.mConstant.mBlueprint=&bp;
        u.mArmy=&army;
        u.mUnknown1D8=i%6;
        u.mVariable.mLayer=LAYER_Land;
        u.mUnitVariable.mMovement=RULEUMT_Land;
        u.mVariable.mUnknown115=d.killed;
        u.mVariable.mTransform28={{d.w,0,d.y,0},{d.x,20,d.z}};
        auto& life=u.EnsureLifecycle();
        life.mUnitMotion=std::make_unique<CUnitMotion>();
        auto& m=*life.mUnitMotion;
        u.mUnitMotion=&m;
        m.mUnit=&u;
        m.mVelocity={d.vx,d.vy,d.vz};
        m.mPreviousVelocity={d.previous[0],d.previous[1],d.previous[2]};
        auto nav=std::make_unique<CAiNavigatorLand>();
        nav->mUnit=&u;
        nav->mStatus=d.active ? AINAVSTATUS_Steering : AINAVSTATUS_Idle;
        nav->mGoal={d.goalX,20,d.goalZ};
        nav->mGoalCell={std::int16_t(d.goalX),std::int16_t(d.goalZ)};
        nav->mMovement=RULEUMT_Land;
        u.mNavigator=nav.get();
        life.mNavigator=std::move(nav);
        if (!d.killed) {
            RegisterUnitNavigation(u);
            auto& agent=*u.mNavigationAgent;
            agent.mSteering.mSpeed=d.speed;
            agent.mFacingX=d.fx;
            agent.mFacingZ=d.fz;
            agent.mDisplacement={d.vx,d.vz};
            if (i>=16) agent.mSteering.mVelocity=agent.mDisplacement;
            if (d.active) u.mNavigator->SetSpeedThroughGoal(true);
        }
        return result;
    }
    // Exercise the same grouping call as Unit post-load, once all command
    // members are available. Only the source gets a previously active slot.
    void Group(Ptr* batch,bool seed) {
        CUnitCommand cmd;
        cmd.mUnits.mMembers.resize(8,nullptr);
        for (U j=0;j<8;++j) cmd.mUnits.mMembers[j]=batch[commandOrder[j]].get();
        cmd.mUnknown120=true;
        cmd.mTarget.mType=2;
        cmd.mTarget.mPosition={660,0,335};
        FormCommandGroups(*batch[0],cmd);
        cmd.mUnits.mMembers.resize(0,nullptr);
        for (U j=0;j<8;++j) {
            auto& a=*batch[j]->mNavigationAgent;
            auto group=a.mGroup.lock();
            Check(bool(group));
            auto& slot=group->mState.mSlots.at(a.mSteering.mGroupIndex);
            Check((slot.mFlags35&7)==4 && slot.mUnknown2C==1);
            if (seed) {
                slot.mFlags35=1;
                slot.mPrevious={targets[j][0],targets[j][1]};
                slot.mUnknown2C=samples[j].speed*.25f;
            }
        }
    }
    void Release(Ptr& u) {
        UnregisterUnitNavigation(*u);
        u->mArmy=nullptr;
        u.reset();
    }
    void Save(FILE* file,U i) {
        Check(!ActiveUnitInstances());
        Ptr batch[8];
        for (U j=0;j<Count(i);++j) batch[j]=Make(Index(i,j));
        if (Count(i)==8) Group(batch,i==0);
        {
            BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            out.PreRegisterOwned(REF_MakeDynamic(&sim));
            out.PreRegisterOwned(REF_MakeDynamic(&bp));
            out.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<Count(i);++j) {
                RRef owner{};
                out.WritePointer(REF_MakeDynamic(batch[Entry(i,j)].get()),kTrackOwned,&owner);
            }
        }
        for (U j=0;j<Count(i);++j) Release(batch[j]);
    }
    void Observe(const Ptr& u,U i,bool after) {
        Sample d(i);
        Check(u->mUnitMotion && u->mNavigationAgent && u->mUnitMotion->mUnit==u.get() && u->mArmy==&army);
        auto& a=*u->mNavigationAgent;
        auto& m=*u->mUnitMotion;
        for (auto v:{m.mVelocity,m.mPreviousVelocity})
            for (float x:{v.x,v.y,v.z}) Show(Bits(x));
        Check(m.mVelocity.x==d.vx && m.mVelocity.y==d.vy && m.mVelocity.z==d.vz);
        Check(m.mPreviousVelocity.x==d.previous[0] && m.mPreviousVelocity.y==d.previous[1] &&
              m.mPreviousVelocity.z==d.previous[2]);
        Check(u->mNavigator && static_cast<CAiNavigatorLand*>(u->mNavigator)->mUnit==u.get());
        Show(u->mNavigator->GetStatus());
        Show(Bits(a.mPosition.x));Show(Bits(a.mPosition.z));Show(a.mUnknown28);
        for (float x:{a.mDirection.x,a.mDirection.z,a.mCurrentHeading,a.mHeading,a.mSteering.mSpeed,
                          a.mFacingX,a.mFacingZ,a.mUnknown6C,a.mDisplacement.x,a.mDisplacement.z,
                          a.mSteering.mVelocity.x,a.mSteering.mVelocity.z}) Show(Bits(x));
        Show(a.mFlags&1);
        if (!after) {
            Check(!a.mSteering.mSpeed && !a.mDisplacement.x && !a.mDisplacement.z);
            Check(!a.mSteering.mVelocity.x && !a.mSteering.mVelocity.z && !a.HasGroup());
            Check(u->mNavigator->GetStatus()==(d.active ? AINAVSTATUS_Thinking : AINAVSTATUS_Idle));
            Check(a.mPosition.x==d.x && a.mPosition.z==d.z);
            Check(a.mFacingX==a.mDirection.x && a.mFacingZ==a.mDirection.z);
        } else if (i<16) {
            Check(a.mSteering.mSpeed==(d.active ? 1.f : 0.f));
            Check(a.mPosition.x==firstStep[i][0] && a.mPosition.z==firstStep[i][1]);
        }
    }
    void Load(FILE* file,U i) {
        Check(!ActiveUnitInstances());
        Ptr batch[8];
        {
            BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            in.PreRegister(REF_MakeDynamic(&sim));
            in.PreRegister(REF_MakeDynamic(&bp));
            in.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<Count(i);++j) {
                RRef owner{};
                auto* info=in.ReadPointer(&owner);
                Check(info && info->mObj && info->mType==RTYPE_Of<Unit>());
                info->mState=kTrackOwned;
                batch[Entry(i,j)].reset(static_cast<Unit*>(info->mObj));
            }
        }
        for (U j=0;j<Count(i);++j) Observe(batch[j],Index(i,j),false);
        if (Count(i)==8) Group(batch,false);
        // The coasting command reenables speed-through-goal before steering.
        if (i==1) for (const auto& u:batch) u->mNavigator->SetSpeedThroughGoal(true);
        planner.Tick(.1f);
        for (U j=0;j<Count(i);++j) Observe(batch[j],Index(i,j),true);
        std::puts("");
        for (U j=0;j<Count(i);++j) Release(batch[j]);
    }
};
} // namespace motionrestart
int main(int argc,char** argv) {
    return entityser::Run<motionrestart::Native>(argc>1?std::atoi(argv[1]):512);
}
