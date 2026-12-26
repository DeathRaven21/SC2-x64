#include "ThrustManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "EntityBoneLua.h"
#include "LuaVectorMath.h"
#include "Orientation.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <algorithm>
#include <type_traits>

namespace Moho {
namespace {
using Thrust=CThrustManipulator;

LuaMetatableFactory& ThrustMethods() {                                        // 0x1577d7c
    static LuaMetatableFactory factory{LuaSaveSlot::Thrust};
    return factory;
}

template<class Archive> void Fields(Archive* a,void* object,int,gpg::RRef*) {   // 0x728630, 0x7287d0
    using namespace ani_fields;
    auto& m=*static_cast<Thrust*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    if constexpr (std::is_same_v<Archive,gpg::ReadArchive>) a->ReadString(&m.mLabel);
    else a->WriteString(m.mLabel);
    Value(*a,m.mBone);
    Value(*a,m.mUnknownA8);
    Field(*a,m.mMinimum);
    Field(*a,m.mMaximum);
    Value(*a,m.mTurnForceMult);
    Value(*a,m.mTurnSpeed);
    Field(*a,m.mForward);
    Field(*a,m.mCurrent);
}
} // namespace

void CThrustManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Thrust> type("CThrustManipulator",".?AVCThrustManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Thrust> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}

gpg::RType* CThrustManipulator::GetClass() const { return gpg::RTYPE_Of<Thrust>(); }
gpg::RRef CThrustManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CThrustManipulator::CThrustManipulator(Unit& unit,const char* label,int bone)
    : IAniManipulator(unit.mActor ? *unit.mActor : throw std::logic_error("thrust controller needs an actor"),
                      unit.mSim ? *unit.mSim : throw std::logic_error("thrust controller needs a simulation"),0),
      mUnit(&unit),mLabel(label ? label:""),mBone(bone) {
    if (mSim->mLua) Initialize(ThrustMethods().Get(mSim->mLua));
    AddBone(bone);
    if (auto* pose=unit.CurrentPose()) {
        if (auto* b=pose->Bone(bone)) {
            mForward=draw::RotateZ(b->mLocal.rotation);
            mCurrent=draw::AlignDirections(mForward,{0,1,0});
        }
    }
}

void CThrustManipulator::Update() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead() || !unit->mUnitMotion || !mController ||
        !mController->mPose || mBones.empty()) return;
    auto* bone=mController->mPose->Bone(mBones[0].index);
    if (!bone) return;
    auto& motion=*unit->mUnitMotion;
    auto* bp=unit->GetUnitBlueprint();
    auto force=bp && bp->mAir.mCanFly ? motion.mRequestedForce:motion.mVelocity*5.f;
    const auto turn=draw::AxisAngle({0,1,0},motion.mAngularMomentum.y);
    auto offset=unit->WorldPose(mBone).position-unit->GetPosition();
    force=force+(turn.Rotate(offset)-offset)*mTurnForceMult;
    if (force.y<0) force.y*=-1;

    const auto q=bone->World().rotation;
    auto local=Quaternionf{q.w,-q.x,-q.y,-q.z}.Rotate(force);
    // The original limits roll and pitch separately. The yaw limits are retained in the archive.
    float roll=std::max(mMinimum.x,std::min(mMaximum.x,float(draw::Atan2(local.x,local.y))));
    float pitch=std::max(mMinimum.y,std::min(mMaximum.y,float(draw::Atan2(local.z,local.y))));
    gpg::Vector3 direction=draw::AxisAngle({0,0,1},roll).Rotate({0,100,0});
    direction=draw::AxisAngle({1,0,0},pitch).Rotate(direction);
    draw::Normalize(direction);
    bool reached=false;
    mCurrent=draw::StepRotation(mCurrent,draw::AlignDirections(mForward,direction),mTurnSpeed,reached);
    bone->Rotate(mCurrent);
}

namespace {
int Create(lua_State* L) {                                                     // 0x727bb0
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    auto* label=LuaArgument(L,2).ToString();
    int bone=LookupBone(*unit->mActor,LuaArgument(L,3));
    auto p=std::make_unique<Thrust>(*unit,label,bone);
    if (!p->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    p.release();
    return 1;
}

int Params(lua_State* L) {                                                     // 0x727d60
    auto& m=*ani_lua::Require<Thrust>(L);
    auto number=[&](int i) { return LuaArgument(L,i).ToNumber(); };
    m.mMinimum={number(2),number(4),number(6)};
    m.mMaximum={number(3),number(5),number(7)};
    m.mTurnForceMult=number(8);
    m.mTurnSpeed=number(9);
    return 0;
}
} // namespace

ThrustLuaBindings::ThrustLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.ThrustManipulator",ThrustMethods(),"CThrustManipulator"),
      mBase(groups.sim,ThrustMethods(),AniManipulatorMethods(),"CThrustManipulator",
            "derived from IAniManipulator"),
      mCreate(groups.sim,{"CreateThrustController","CreateThrustController(unit, label, thrustBone)",
                         ani_lua::Invoke<Create>}),
      mParams(groups.sim,{"SetThrustingParam",
              "ThrustManipulator:SetThrustingParam(minRoll, maxRoll, minPitch, maxPitch, minYaw, maxYaw, turnForceMult, turnSpeed)",
              ani_lua::Invoke<Params>},"CThrustManipulator",&ThrustMethods()) {
    Thrust::RegisterReflection();
}
} // namespace Moho
