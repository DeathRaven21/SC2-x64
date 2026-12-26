#include "RotateManipulator.h"
#include "AimMath.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "EntityBoneLua.h"
#include "LuaVectorMath.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Rot=CRotateManipulator;

LuaMetatableFactory& RotateMethods() {                                       // 0x1577d5c
    static LuaMetatableFactory factory{LuaSaveSlot::Rotate};
    return factory;
}

template<class Archive> void Fields(Archive* ar,void* object,int,gpg::RRef*) { // 0x7228f0, 0x7229f0
    using namespace ani_fields;
    auto& m=*static_cast<Rot*>(object);
    Field(*ar,static_cast<IAniManipulator&>(m));
    Value(*ar,m.mHasGoal);
    Value(*ar,m.mSpinDown);
    Field(*ar,m.mAxis);
    Value(*ar,m.mAngle);
    Value(*ar,m.mGoal);
    Value(*ar,m.mSpeed);
    Value(*ar,m.mTargetSpeed);
    Value(*ar,m.mAccel);
    Value(*ar,m.mFollowBone);
}

constexpr float speedFactor=.001745329238474369f;                             // 0x13b66bc
constexpr float accelFactor=.0001745329354889691f;                            // 0x13b66b8
} // namespace

void CRotateManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Rot> type("CRotateManipulator",".?AVCRotateManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Rot> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}

gpg::RType* CRotateManipulator::GetClass() const { return gpg::RTYPE_Of<Rot>(); }
gpg::RRef CRotateManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CRotateManipulator::CRotateManipulator(CAniActor& actor,Sim& sim,int bone,gpg::Vector3 axis)
    : IAniManipulator(actor,sim,0),mAxis(axis) {
    Initialize(sim.mLua ? RotateMethods().Get(sim.mLua):LuaObject{});
    AddBone(bone);
    Set(true);
}

void CRotateManipulator::SetGoal(float degrees) {
    mHasGoal=true;
    mGoal=degrees*draw::RadiansPerDegree;
    Set(mGoal==mAngle);
}

void CRotateManipulator::SetSpeed(float speed) { mSpeed=speed*speedFactor; }

void CRotateManipulator::SetTargetSpeed(float speed) {
    mTargetSpeed=speed*speedFactor;
    Set(mSpeed==mTargetSpeed);
}

void CRotateManipulator::SetAccel(float accel) { mAccel=accel*accelFactor; }

bool CRotateManipulator::SetCurrentAngle(float radians) {
    if (!mController || !mController->mPose || mBones.empty()) return false;
    auto* bone=mController->mPose->Bone(mBones[0].index);
    if (!bone) return false;
    bone->mFlags|=CAniPoseBone::Flag4;
    bone->Rotate(draw::AxisAngle(mAxis,radians));
    mAngle=radians;
    return true;
}

void CRotateManipulator::Update() {
    if (mBones.empty() || !(mBones[0].flags&0x8000) || !mController || !mController->mPose) return;
    auto& pose=*mController->mPose;
    if (mFollowBone>=0) {
        if (auto* follow=pose.Bone(mFollowBone)) {
            auto q=follow->World().rotation;
            mGoal=float(draw::Atan2(2.f*(q.z*q.x+q.w*q.y),1.f-2.f*(q.x*q.x+q.y*q.y)));
        }
    }
    if (mSpinDown && mAccel!=0) {
        float threshold=mTargetSpeed*.2f;
        if (mSpeed>threshold) {
            if (mAccel>std::abs(mSpeed)) mSpeed=threshold;
            else mSpeed=float(double(mSpeed)+std::copysign(double(mAccel),-double(mSpeed)));
            mAngle=draw::WrapAngle(mAngle+mSpeed);
            Set(false);
        } else if (threshold>=std::abs(mAngle)) {
            mSpeed=0;
            mAngle*=.5f;
            Set(true);
        } else {
            mAngle=draw::WrapAngle(mAngle+threshold);
            Set(false);
        }
    } else if (mHasGoal) {
        float delta=draw::WrapAngle(mGoal-mAngle);
        if (mSpeed>=std::abs(delta)) {
            mAngle=mGoal;
            Set(true);
        } else {
            mAngle=float(double(mAngle)+std::copysign(double(mSpeed),delta));
            Set(false);
        }
    } else {
        if (mAccel!=0 && mSpeed!=mTargetSpeed) {
            double delta=double(mTargetSpeed)-mSpeed;
            if (mAccel>std::abs(delta)) mSpeed=mTargetSpeed;
            else mSpeed=float(double(mSpeed)+std::copysign(double(mAccel),delta));
        }
        Set(mSpeed==mTargetSpeed);
        mAngle=draw::WrapAngle(mAngle+mSpeed);
    }
    if (auto* bone=pose.Bone(mBones[0].index)) bone->Rotate(draw::AxisAngle(mAxis,mAngle));
}

namespace {
using ani_lua::Invoke;
gpg::Vector3 Axis(const char* axis) {
    gpg::Vector3 v{};
    if (!axis) return v;
    if (*axis=='+') ++axis;
    float sign=*axis=='-' ? -1.f:1.f;
    if (sign<0) ++axis;
    if (!*axis || axis[1]) return v;
    switch (*axis) {
        case 'x':case 'X':v.x=sign;break;
        case 'y':case 'Y':v.y=sign;break;
        case 'z':case 'Z':v.z=sign;break;
    }
    return v;
}

int Create(lua_State* L) {                                                    // 0x7210a0
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    int bone=LuaBoneIndex(*unit,LuaArgument(L,2));
    if (bone>=0 && LuaArgument(L,2).IsNumber()) unit->BoneCount();
    auto axis=Axis(LuaArgument(L,3).ToString());
    auto p=std::make_unique<Rot>(*unit->mActor,*unit->mSim,bone,axis);
    if (!lua_isnoneornil(L,4)) {
        p->SetGoal(LuaArgument(L,4).ToNumber());
        p->SetSpeed(std::numeric_limits<float>::infinity());                   // 0x1075e00
    }
    if (!lua_isnoneornil(L,5)) p->SetSpeed(LuaArgument(L,5).ToNumber());
    if (!lua_isnoneornil(L,6)) p->SetAccel(LuaArgument(L,6).ToNumber());
    if (!lua_isnoneornil(L,7)) p->SetTargetSpeed(LuaArgument(L,7).ToNumber());
    if (!p->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    p.release();
    return 1;
}

// These callbacks pop exactly one argument and return the previous slot.
int Previous(lua_State* L) { lua_pop(L,1);return 1; }

int SpinDown(lua_State* L) {                                                  // 0x721540
    ani_lua::Require<Rot>(L)->mSpinDown=LuaArgument(L,2).ToBoolean();
    return Previous(L);
}
template<void (Rot::*method)(float)> int Set(lua_State* L) {
    (ani_lua::Require<Rot>(L)->*method)(LuaArgument(L,2).ToNumber());
    return Previous(L);
}
int ClearGoal(lua_State* L) {                                                 // 0x721830
    ani_lua::Require<Rot>(L)->mHasGoal=false;
    return 0;
}
template<bool clear> int Follow(lua_State* L) {                               // 0x721de0, 0x721f20
    auto& p=*ani_lua::Require<Rot>(L);
    p.SetFollowBone(clear || !p.mController ? -1:LookupBone(*p.mController,LuaArgument(L,2)));
    return Previous(L);
}
int GetCurrent(lua_State* L) {                                               // 0x722080
    lua_pushnumber(L,ani_lua::Require<Rot>(L)->mAngle*57.295780181884766f);
    return 1;
}
int SetCurrent(lua_State* L) {                                               // 0x7221d0
    ani_lua::Require<Rot>(L)->SetCurrentAngle(LuaArgument(L,2).ToNumber()*draw::RadiansPerDegree);
    return Previous(L);
}

const LuaBinding entries[]{
    {"CreateRotator","manip = CreateRotator(unit, bone, axis, [goal], [speed], [accel], [goalspeed])",Invoke<Create>},
    {"SetSpinDown","RotateManipulator:SetSpinDown(self, flag)",Invoke<SpinDown>},
    {"SetGoal","RotateManipulator:SetGoal(self, degrees)",Invoke<Set<&Rot::SetGoal>>},
    {"ClearGoal","RotateManipulator:ClearGoal()",Invoke<ClearGoal>},
    {"SetSpeed","RotateManipulator:SetSpeed(self, degrees_per_second)",Invoke<Set<&Rot::SetSpeed>>},
    {"SetTargetSpeed","RotateManipulator:SetTargetSpeed(degrees_per_second)",Invoke<Set<&Rot::SetTargetSpeed>>},
    {"SetAccel","RotateManipulator:SetAccel(degrees_per_second_squared)",Invoke<Set<&Rot::SetAccel>>},
    {"ClearFollowBone","RotateManipulator:ClearFollowBone()",Invoke<Follow<true>>},
    {"SetFollowBone","RotateManipulator:SetFollowBone(bone)",Invoke<Follow<false>>},
    {"GetCurrentAngle","RotateManipulator:GetCurrentAngle()",Invoke<GetCurrent>},
    {"SetCurrentAngle","RotateManipulator:SetCurrentAngle(angle)",Invoke<SetCurrent>}
};
} // namespace

RotateLuaBindings::RotateLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.RotateManipulator",RotateMethods(),"CRotateManipulator"),
      mBase(groups.sim,RotateMethods(),AniManipulatorMethods(),"CRotateManipulator",
            "derived from IAniManipulator") {
    Rot::RegisterReflection();
    mMethods[0]=std::make_unique<CScrLuaBinder>(groups.sim,entries[0]);
    for (unsigned i=1;i<mMethods.size();++i)
        mMethods[i]=std::make_unique<CScrLuaBinder>(groups.sim,entries[i],"CRotateManipulator",&RotateMethods());
}
} // namespace Moho
