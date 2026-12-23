// SC2_CA_U01, seed 73531. One moving unit and an already airborne shot.
// Exercises the real Unit archive and steering path without a map, Lua or a device.
#include "../src/moho/CollisionPrimitive.h"
#include "../src/moho/NavigationSteer.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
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

namespace {
void Require(bool ok,const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Checkpoint {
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
    Checkpoint() {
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

    Ptr Create() {
        Ptr unit=std::make_unique<Unit>(sim,0x100);
        auto& u=*unit;
        CountUnitInstance(u);
        InitializeUnitConstants(u.mUnitConstant);
        u.mConstant.mEntity={1048578u};
        u.mConstant.mBlueprint=&bp;
        u.mArmy=&army;
        u.mVariable.mLayer=LAYER_Land;
        u.mUnitVariable.mMovement=RULEUMT_Land;
        u.mVariable.mTransform28={{.149894327f,0,-.988701999f,0},{576.773438f,110.014603f,452.269745f}};
        auto& life=u.EnsureLifecycle();
        life.mUnitMotion=std::make_unique<CUnitMotion>();
        u.mUnitMotion=life.mUnitMotion.get();
        u.mUnitMotion->mUnit=&u;
        u.mUnitMotion->mVelocity={-.118560664f,0,-.382025361f};
        auto nav=std::make_unique<CAiNavigatorLand>();
        nav->mUnit=&u;
        nav->mStatus=AINAVSTATUS_Steering;
        nav->mGoal={572.5f,110.f,438.5f};
        nav->mGoalCell={572,438};
        nav->mMovement=RULEUMT_Land;
        u.mNavigator=nav.get();
        life.mNavigator=std::move(nav);
        RegisterUnitNavigation(u);
        auto& a=*u.mNavigationAgent;
        a.mSteering.mSpeed=4;
        a.mDisplacement={-.118560664f,-.382025361f};
        SetSteeringGoal(a,{572.5f,438.5f});
        return unit;
    }
    void Save(const std::shared_ptr<FILE>& file,Unit* unit) {
        BinaryWriteArchive out(file);
        out.PreRegisterOwned(REF_MakeDynamic(&sim));
        out.PreRegisterOwned(REF_MakeDynamic(&bp));
        out.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        RRef owner{};
        out.WritePointer(REF_MakeDynamic(unit),kTrackOwned,&owner);
    }
    Ptr Load(const std::shared_ptr<FILE>& file) {
        BinaryReadArchive in(file);
        in.PreRegister(REF_MakeDynamic(&sim));
        in.PreRegister(REF_MakeDynamic(&bp));
        in.PreRegister(REF_MakeDynamic<SimArmy>(&army));
        RRef owner{};
        auto* info=in.ReadPointer(&owner);
        Require(info && info->mObj && info->mType==RTYPE_Of<Unit>(),"unit restore");
        info->mState=kTrackOwned;
        return Ptr(static_cast<Unit*>(info->mObj));
    }
    void Release(Ptr& unit) {
        UnregisterUnitNavigation(*unit);
        unit->mArmy=nullptr;
        unit.reset();
        Require(!ActiveUnitInstances(),"unit leak");
    }
    gpg::Vector3 Step(Unit& unit,bool loaded) {
        auto& a=*unit.mNavigationAgent;
        auto motion=unit.mUnitMotion->mVelocity;
        Require(motion.x==-.118560664f && motion.z==-.382025361f,"archived motion");
        Require(a.mSteering.mSpeed==(loaded ? 0.f:4.f),"agent speed at checkpoint");
        Require(unit.mNavigator->GetStatus()==(loaded ? AINAVSTATUS_Thinking:AINAVSTATUS_Steering),
                "navigator status at checkpoint");
        Require(a.mSteering.mGoal.x==572.5f && a.mSteering.mGoal.z==438.5f,"goal");
        planner.Tick(.1f);
        Require(a.mSteering.mSpeed==(loaded ? 1.f:4.f),"agent speed after one beat");
        auto p=a.mPosition;
        std::printf("%s x %.9g z %.9g speed %.9g\n",loaded?"loaded":"direct",p.x,p.z,a.mSteering.mSpeed);
        Require(std::fabs(p.x-(loaded?576.743774f:576.654846f))<.0001f &&
                std::fabs(p.z-(loaded?452.174225f:451.887726f))<.0001f,"first position");
        return p;
    }
};

// Projectile 268435582 is already airborne at the checkpoint. Both runs
// give exactly the same trajectory at tick 171. Only the target pose changes.
bool Sweep(gpg::Vector3 p,float y) {
    using Vec=gpg::Vector3;
    draw::Box3f shape{};
    shape.center={p.x,y+.725f,p.z};
    shape.axis[0]={-.955062866f,0,.296403468f};
    shape.axis[1]={0,1,0};
    shape.axis[2]={-.296403468f,0,-.955062866f};
    shape.extent={.4f,.725f,.4f};
    DColPrimBox box(shape,{0,.725f,0});
    const Vec from{575.888977f,110.75219f,452.078064f};
    const Vec speed{25.9621449f,-.52310431f,-14.9633675f};
    const Vec gravity{0,-4.9f,0};
    const Vec to=from+(speed+gravity*.1f+speed)*.05f;
    const Vec margin=(to-from)*.1f;
    CollisionHit contact{};
    if (!box.IntersectSegment(from-margin,to+margin,contact)) return false;
    Require(std::fabs(contact.position.x-576.233459f)<.0001f &&
            std::fabs(contact.position.y-110.741997f)<.0001f &&
            std::fabs(contact.position.z-451.879486f)<.0001f,"contact position");
    return true;
}
} // namespace

int main() {
    try {
        Checkpoint test;
        auto* stream=std::tmpfile();
        Require(stream!=nullptr,"temporary archive");
        std::shared_ptr<FILE> file(stream,std::fclose);
        auto unit=test.Create();
        test.Save(file,unit.get());
        auto direct=test.Step(*unit,false);
        test.Release(unit);
        std::rewind(stream);
        unit=test.Load(file);
        auto restored=test.Step(*unit,true);
        test.Release(unit);
        Require(Sweep(direct,110.015076f),"direct shot missed");
        Require(!Sweep(restored,110.014755f),"restored shot unexpectedly hit");
        // Swap heights to isolate the horizontal movement difference.
        Require(Sweep(direct,110.014755f) && !Sweep(restored,110.015076f),"height control");
        std::puts("U01 archive and projectile sweep passed. Direct hit and restored miss reproduced.");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"u01archive %s\n",e.what());
        return 1;
    }
}
