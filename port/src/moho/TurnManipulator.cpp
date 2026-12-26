#include "TurnManipulator.h"
#include "AimMath.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "EntityBoneLua.h"
#include "NavigationAgent.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitMotion.h"
#include <cmath>

namespace Moho {
namespace {
using Turn=CTurnManipulator;
LuaMetatableFactory& TurnMethods() {                                           // 0x1577d84
    static LuaMetatableFactory factory{LuaSaveSlot::Turn};
    return factory;
}

template<class Archive> void Fields(Archive* a,void* object,int,gpg::RRef*) {   // 0x72a0f0, 0x72a250
    using namespace ani_fields;
    auto& m=*static_cast<Turn*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Value(*a,m.mBone);
    Value(*a,m.mTurnSpeed);
    Value(*a,m.mAngle);
    Field(*a,m.mCurrent);
    Field(*a,m.mMinimum);
    Field(*a,m.mMaximum);
    Value(*a,m.mInvert);
}
} // namespace

void CTurnManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Turn> type("CTurnManipulator",".?AVCTurnManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Turn> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
gpg::RType* CTurnManipulator::GetClass() const { return gpg::RTYPE_Of<Turn>(); }
gpg::RRef CTurnManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CTurnManipulator::CTurnManipulator(Unit& unit,int bone,bool invert)
    : IAniManipulator(*unit.mActor,*unit.mSim,0),mUnit(&unit),mBone(bone),mInvert(invert),
      mMinimum{-.1f,-.1f,-.1f},mMaximum{.1f,.1f,.1f} {
    Initialize(mSim->mLua ? TurnMethods().Get(mSim->mLua):LuaObject{});
    AddBone(bone);
}

void CTurnManipulator::Update() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead() || !unit->mUnitMotion) return;
    const auto goal=unit->mUnitMotion->mDestination;
    if (!unit->mNavigationAgent) {
        const auto d=unit->GetPosition()-goal;
        if (d.z*d.z+d.x*d.x+d.y*d.y<1.f) return;
    }
    TurnTo(goal);
}

void CTurnManipulator::TurnTo(gpg::Vector3 destination) {
    auto* unit=mUnit.Get();
    if (!unit) return;
    const auto& transform=unit->GetTransform();
    const auto d=destination-transform.position;
    const float length=float(draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x));
    const auto& q=transform.rotation;
    const Quaternionf inverse{q.w,-q.x,-q.y,-q.z};
    auto local=inverse.Rotate(length>0 ? d*(1.f/length):gpg::Vector3{});
    if (auto* agent=unit->mNavigationAgent)
        local=inverse.Rotate({agent->mFacingX,0,agent->mFacingZ});
    float desired=float(draw::Atan2(local.x,local.z));
    if (mInvert) desired=-desired;
    auto delta=draw::WrapAngle(double(desired)-mAngle);
    if (std::abs(delta)>mTurnSpeed) delta=std::copysign(mTurnSpeed,delta);
    mAngle=draw::WrapAngle(double(mAngle)+delta);

    if (!mController || !mController->mPose) return;
    auto* bone=mController->mPose->Bone(mBone);
    if (!bone) return;
    mCurrent=draw::RotationY(mAngle);
    // The limits are applied to quaternion components, before normalization.
    auto limit=[](float value,float lo,float hi) {
        if (lo>value) value=lo;
        return hi>value ? value:hi;
    };
    mCurrent.x=limit(mCurrent.x,mMinimum.x,mMaximum.x);
    mCurrent.y=limit(mCurrent.y,mMinimum.y,mMaximum.y);
    mCurrent.z=limit(mCurrent.z,mMinimum.z,mMaximum.z);
    draw::Normalize(mCurrent);
    bone->Rotate(mCurrent);
}

namespace {
int Create(lua_State* L) {                                                     // 0x729580
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    int bone=LookupBone(*unit->mActor,LuaArgument(L,2));
    auto p=std::make_unique<Turn>(*unit,bone,LuaArgument(L,3).ToBoolean());
    if (!p->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    p.release();
    return 1;
}

int Speed(lua_State* L) {                                                      // 0x729730
    auto& m=*ani_lua::Require<Turn>(L);
    m.mTurnSpeed=LuaArgument(L,2).ToNumber();
    return 0;
}

int Params(lua_State* L) {                                                     // 0x7298a0
    auto& m=*ani_lua::Require<Turn>(L);
    auto number=[&](int i) { return LuaArgument(L,i).ToNumber(); };
    m.mMinimum={number(2),number(4),number(6)};
    m.mMaximum={number(3),number(5),number(7)};
    return 0;
}
} // namespace

TurnLuaBindings::TurnLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.TurnManipulator",TurnMethods(),"CTurnManipulator"),
      mBase(groups.sim,TurnMethods(),AniManipulatorMethods(),"CTurnManipulator",
            "derived from IAniManipulator"),
      mCreate(groups.sim,{"CreateTurnController","CreateTurnController(unit, turnBone, invert)",
                         ani_lua::Invoke<Create>}),
      mSpeed(groups.sim,{"SetTurningSpeed","TurnManipulator:SetTurningSpeed(turnSpeed)",
                        ani_lua::Invoke<Speed>},"CTurnManipulator",&TurnMethods()),
      mParams(groups.sim,{"SetTurningParams",
              "TurnManipulator:SetTurningParams(xMin, xMax, yMin, yMax, zMin, zMax)",
              ani_lua::Invoke<Params>},"CTurnManipulator",&TurnMethods()) {
    Turn::RegisterReflection();
}
} // namespace Moho
