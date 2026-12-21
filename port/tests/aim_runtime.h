#pragma once
#include "../src/moho/AimManipulator.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"
#include "aimcontrol_fixture.h"
extern "C" {
#include <lua.h>
}

namespace aimtest {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct NativeRuntime {
    Data data;
    ScriptState vm;
    Spec spec;
    Sim sim;
    HeightMap heights{16,16};
    STIMap map{heights};
    RWeaponBlueprint bp{"turret",&spec};
    RProjectileBlueprint projectile{"shell",&spec};
    Unit unit{&sim};
    CUnitMotion motion{unit};
    Entity target;
    std::unique_ptr<UnitWeapon> weapon=std::make_unique<UnitWeapon>();
    lua_State* L=vm.Get();
    explicit NativeRuntime(Data d) : data(d) {
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("aim.scm",gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        auto current=std::make_shared<CAniPose>(1,mesh);
        unit.mActor=std::make_unique<CAniActor>(current,std::make_shared<CAniPose>(*current));
        sim.mLua=L;
        sim.mMap=&map;
        heights.Fill({0,0,17,17},0);
        heights.Fill({7,0,10,17},4);
        unit.mVariable.mTransform28={{.8f,0,.6f,0},{3,2,4}};
        unit.mVariable.mTransform44.position={3,2,4};
        motion.mVelocity=d.velocity;
        if (d.motion) unit.mUnitMotion=&motion;
        bp.mValidateFiringTrajectory=d.validate;
        bp.mBallisticArc=ERuleBPWeaponBallisticArc(d.arc);
        bp.mFiringTolerance=d.tolerance;
        bp.mTargetCheckInterval=d.interval;
        bp.mLeadTarget=d.lead;
        bp.mYawOnlyOnTarget=d.yawOnly;
        bp.mHeadingArcCenter=d.center;
        bp.mHeadingArcRange=d.range;
        bp.mMuzzleVelocity=d.speed;
        bp.mMuzzleVelocityReduceDistance=d.reduce;
        bp.mMaxRadius=200;
        auto& p=projectile.mPhysics;
        p.mTrackTarget=d.seeker;
        p.mUseGravity=d.gravity;
        p.mMaxSpeed=25;
        CAimManipulator::useAltBallistics=d.alt;
        weapon->InitializeAim(unit,bp,d.hasPhysics ? &projectile:nullptr,0);
        weapon->SetAimLabel(d.active);
        CScriptObject::Register(L);
        Check(!vm.Run(init,"@fixture"));
        lua_getglobal(L,"weapon");
        Check(weapon->Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
};
} // namespace aimtest
