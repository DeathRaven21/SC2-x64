#include "BuilderArm.h"
#include "AiBuilder.h"
#include "AniActor.h"
#include "AniLua.h"
#include <stdexcept>
#include "BlueprintType.h"
#include "BoundsTree.h"
#include "EntityScript.h"
#include "LuaFactory.h"
#include "AimMath.h"
#include "Unit.h"

namespace Moho {
using namespace gpg;

LuaMetatableFactory& AniManipulatorMethods() {                                // 0x631740, 0x638f90
    static LuaMetatableFactory factory{LuaSaveSlot::Manipulator};
    return factory;
}
LuaMetatableFactory& BuilderArmMethods() {                                    // 0x631710, 0x638f70
    static LuaMetatableFactory factory{LuaSaveSlot::BuilderArm};
    return factory;
}

LuaObject IAniManipulator::Prototype(lua_State* state) {
    return state ? AniManipulatorMethods().Get(state) : LuaObject{};
}
LuaObject CBuilderArmManipulator::Prototype(lua_State* state) {                 // 0x70e560
    return state ? BuilderArmMethods().Get(state) : LuaObject{};
}

void BUILDERARM_RegisterTypes() {
    CScriptEvent::RegisterReflection();
    static BlueprintType<IAniManipulator> base("IAniManipulator",".?AVIAniManipulator@Moho@@",
        [](auto& t) { t.template Base<CScriptEvent>(); });
    static BlueprintType<CBuilderArmManipulator> arm("CBuilderArmManipulator",
        ".?AVCBuilderArmManipulator@Moho@@",[](auto& t) {
            t.Defaults();
            t.template Base<IAniManipulator>();
        });
}

RType* IAniManipulator::GetClass() const { return RTYPE_Of<IAniManipulator>(); }
RRef IAniManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }
RType* CBuilderArmManipulator::GetClass() const { return RTYPE_Of<CBuilderArmManipulator>(); }
RRef CBuilderArmManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

IAniManipulator::IAniManipulator(CAniActor& controller,Sim& sim,int priority)
    : IAniManipulator(controller,&sim,priority) {}

IAniManipulator::IAniManipulator(CAniActor& controller,Sim* sim,int priority)
    : mPriority(priority),mController(&controller),mSim(sim),mEnabled(true) {
    controller.Insert(*this);
}

void IAniManipulator::SetPriority(int priority) {
    mLink.Unlink();
    mPriority=priority;
    if (mController) mController->Insert(*this);
}

int IAniManipulator::AddBone(int index) {
    Bone entry{index,0x8000,0};
    mBones.InsertRange(mBones.end(),&entry,&entry+1);
    if (mController && mController->mPose) mController->mPose->MarkAnimated(index);
    return int(mBones.size())-1;
}

CBuilderArmManipulator::CBuilderArmManipulator(Unit& u,Sim& sim,int yaw,int pitch,int aim)
    : IAniManipulator(u.mActor ? *u.mActor : throw std::logic_error("builder arm needs an actor"),sim,0),mUnit(&u) {
    Initialize(Prototype(sim.mLua));
    AddBone(yaw);
    AddBone(pitch);
    mAimBone=aim>=0 ? aim : pitch>=0 ? pitch : yaw;
    if (auto* pose=u.CurrentPose()) {
        if (auto* source=pose->SourceBone(yaw)) {
            mYawCenter=float(draw::AimHeading(source->inverse.rotation));
        }
    }
    if (u.mBuilder) u.mBuilder->SetArmReady(false);
}

void CBuilderArmManipulator::SetLimits(float a,float b,float yawStep,float c,float d,float pitchStep) {
    mYawCenter=draw::WrapAngle((double(a)+b)*.5);
    mYawStep=yawStep;
    mYawRange=float(std::abs(double(b)-a)*.5);
    mPitchCenter=draw::WrapAngle((double(c)+d)*.5);
    mPitchStep=pitchStep;
    mPitchRange=float(std::abs(double(d)-c)*.5);
}

Vector3 CBuilderArmManipulator::AimDirection(Vector3 target) const {
    auto* pose=mController ? mController->mPrevious.get() : nullptr;
    auto* bone=pose ? pose->Bone(mAimBone) : nullptr;
    if (!bone) return {};
    auto offset=target-bone->World().position;
    float length=float(draw::Sqrt(offset.z*offset.z+offset.x*offset.x+offset.y*offset.y));
    return length>0 ? offset*(1.f/length) : Vector3{};
}

// 0x70d690. Only yaw contributes the two status bits. The pitch bone still
// rotates when the horizontal aim is within tolerance.
unsigned CBuilderArmManipulator::Turn(CAniPoseBone& bone,Vector3 d,
                                       float center,float range,float step,unsigned flags) {
    if (!(flags&4)) {
        d=draw::Unrotate(bone.World().rotation,d);
    }
    auto& current=flags&1 ? mYaw : mPitch;
    float desired=flags&1 ? float(draw::Atan2(d.x,d.z)) :
        float(double(center)-draw::Pitch(draw::RotationX(center).Rotate(d)));
    float delta;
    if (range>=3.1405928f) delta=draw::WrapAngle(desired-current);
    else {
        auto limited=draw::WrapAngle(desired-center);
        if (!(limited<range)) limited=range;
        if (limited< -range) limited=-range;
        delta=(limited+center)-current;
    }
    if (std::abs(delta)>step) delta=std::copysign(step,delta);
    current=draw::WrapAngle(double(current)+delta);
    if (!(flags&1)) return 0;
    return (std::abs(delta)>1.e-5f ? 2u:0u) |
           (std::abs(draw::WrapAngle(current-desired))>.2617994f ? 1u:0u);
}

bool CBuilderArmManipulator::Track(const Vector3& direction,unsigned flags,bool slow) {
    auto* unit=mUnit.Get();
    auto* current=mController ? mController->mPose.get() : nullptr;
    if (!unit || !current || mBones.size()<2) return false;
    auto& pose=*current;
    unsigned status=0;
    if (auto* yaw=pose.Bone(mBones[0].index)) {
        status=Turn(*yaw,direction,mYawCenter,mYawRange,slow?mYawStep*.25f:mYawStep,flags|1);
        yaw->Rotate(draw::RotationY(mYaw));
    }
    if (auto* pitch=pose.Bone(mBones[1].index)) {
        status|=Turn(*pitch,direction,mPitchCenter,mPitchRange,slow?mPitchStep*.25f:mPitchStep,flags|2);
        pitch->Rotate(draw::RotationX(-mPitch));
    }
    bool moving=status&2;
    if (moving!=mTracking)
        CallEntityMethod(*unit,moving ? "OnStartBuilderTracking":"OnStopBuilderTracking");
    mTracking=moving;
    return !(status&1);
}

void CBuilderArmManipulator::Update() {
    auto* unit=mUnit.Get();
    if (!unit || !unit->mBuilder || unit->IsDead()) return;
    auto target=unit->mBuilder->BuildPosition();
    if (!draw::CompareVectorBytes(target,{})) {
        Track({0,0,1},4,true);
        if (auto* u=mUnit.Get();u && u->mBuilder) u->mBuilder->SetArmReady(false);
        mSet=false;
        return;
    }
    mReady=Track(AimDirection(target),0,false);
    if (auto* u=mUnit.Get();u && u->mBuilder) u->mBuilder->SetArmReady(mReady);
    Set(mReady);
}
} // namespace Moho
