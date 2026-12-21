#include "UnitMotion.h"
#include "AiAttacker.h"
#include "AimMath.h"
#include "BeamGeometry.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
float Heading(Vec from,Vec to) {
    // The two differences stay in x87 registers up to FPATAN.
    return float(std::atan2(double(to.x)-from.x,double(to.z)-from.z));
}

bool AimBody(CUnitMotion& motion,Vec& aim) {
    auto& unit=*motion.mUnit;
    auto* attacker=unit.mAttacker;
    UnitWeapon* w=nullptr;
    auto* target=attacker ? attacker->BodyTarget(w) : nullptr;
    if (!target || !target->IsValid() || !w || !w->mBlueprint) {
        motion.mTurningToTarget=false;
        return false;
    }
    auto& pose=unit.GetTransform();
    auto angle=unit.GetUnitBlueprint()->mAI.mAttacker.mAttackAngle;
    auto arc=w->mBlueprint->mSlavedToBodyArcRange;
    Vec forward=draw::RotateZ(pose.rotation);
    aim=target->Position(false);
    if (angle>0) {
        auto delta=draw::Unit(aim-pose.position);
        float sign=delta.z*forward.x-forward.z*delta.x;
        float radians=angle*(sign>0 ? draw::RadiansPerDegree : -draw::RadiansPerDegree);
        Vec rotated=draw::AxisAngle({0,1,0},radians).Rotate(delta);
        aim.x=pose.position.x+rotated.x;
        aim.z=pose.position.z+rotated.z;
    } else if (arc<180.f) {
        float yaw=Heading(pose.position,aim);
        auto error=std::fabs(draw::WrapAngle(float(yaw-draw::AimHeading(pose.rotation))));
        if (motion.mTurningToTarget) {
            if (error<double(arc)*(draw::RadiansPerDegree*.5f)) motion.mTurningToTarget=false;
        } else if (error>double(arc)*draw::RadiansPerDegree) motion.mTurningToTarget=true;
        auto movement=unit.mUnitVariable.mMovement;
        if (!motion.mTurningToTarget && movement!=RULEUMT_Hover && movement!=RULEUMT_Jump)
            aim=pose.position+forward;
    } else {
        // +0x10c >= 180 with no attack angle reads an uninitialized temporary
        // in the x86 routine. Keep the current facing for an unrestricted arc.
        aim=pose.position+forward;
    }
    return true;
}
} // namespace

void CUnitMotion::AdvanceLayerTransition(VTransform& pose) {
    auto duration=mUnit->GetUnitBlueprint()->mPhysics.mLayerTransitionDuration*10.f;
    auto t=mTransitionTick/duration;
    auto& a=mTransitionStart;
    auto& b=mTransitionEnd;
    pose.position=a.position+(b.position-a.position)*t;
    pose.rotation=draw::Nlerp(a.rotation,b.rotation,t);
    mTransitionTick+=1;
    mUnknown90=false;
    if (mTransitionTick>=duration) mTransitionTick=0;
}

bool CUnitMotion::ApplyNavigation(VTransform& pose) {
    if (mUnit->IsBeingBuilt()) return false;
    if (mTransitionTick!=0) {
        AdvanceLayerTransition(pose);
        return false;
    }
    auto* agent=mUnit->mNavigationAgent;
    bool moving=agent && (agent->mPositionFlags&1);
    if (!moving) {
        Vec aim{};
        bool tracking=AimBody(*this,aim);
        if (!agent) return false;
        if (tracking) agent->mHeading=Heading(pose.position,aim);
        else if (mDirection.x!=0 || mDirection.z!=0) {
            agent->mHeading=float(draw::Atan2(mDirection.x,mDirection.z));
            mDirection={};
        }
    }
    // Heading is the request. The agent's actual orientation uses its
    // current heading, including any turn-rate limit applied this tick.
    auto q=draw::RotationY(agent->mCurrentHeading);
    if (mGroundNormal.y<.9999f) {
        auto tilt=draw::AlignDirections(draw::RotateY(q),mGroundNormal);
        q=draw::Multiply(tilt,q);
    }
    pose.rotation=q;
    pose.position.x=gpg::LoadX87(agent->mPosition.x);
    pose.position.z=gpg::LoadX87(agent->mPosition.z);
    if (moving) mUnknown90=true;
    return moving;
}
} // namespace Moho
