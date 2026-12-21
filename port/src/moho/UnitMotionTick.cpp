#include "UnitMotion.h"
#include "CommandQueue.h"
#include "NavigationAgent.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitTerrain.h"

namespace Moho {
// 0x79bee0 copies the planner's displacement immediately before 0x7b4260.
// Vertical velocity belongs to the motion controller, not the 2D planner.
int CUnitMotion::UpdateFromAgent() {
    if (auto* a=mUnit->mNavigationAgent) {
        mVelocity.x=a->mDisplacement.x;
        mVelocity.z=a->mDisplacement.z;
    }
    return Tick();
}

int CUnitMotion::Tick() {
    auto& u=*mUnit;
    if (u.IsBeingBuilt()) {
        if (u.mVariable.mLayer==LAYER_Sub) SetVerticalMotion(VerticalMotion::Bottom);
        if (!u.IsDead()) return 1;
    }
    auto& bp=*u.GetUnitBlueprint();
    auto pose=u.GetTransform();
    if (!u.mCommandQueue || !u.mCommandQueue->Front()) {
        if (!mLastIdleTick) mLastIdleTick=u.mSim->mTick;
    } else mLastIdleTick=0;
    float interval=1.f;
    if (mState==MotionState::Attached) {
        mVelocity={};
        mPreviousVelocity={};
        if (auto* parent=u.mParent.Get()) {
            auto* builder=parent->AsUnit();
            if (!builder || builder->mBuildTarget.Get()!=&u) ChangeUnitLayer(u,parent->mVariable.mLayer);
            return 1;
        }
        SetMotionState(bp.mAir.mCanFly ? MotionState::None:MotionState::Ballistic);
        ChangeUnitLayer(u,LAYER_Air);
        mUnknown90=true;
    } else if (mState==MotionState::Ballistic) {
        auto layer=u.mVariable.mLayer;
        if (layer==LAYER_Air || layer==LAYER_Water || layer==LAYER_Sub)
            interval=AdvanceBallistic(pose,layer==LAYER_Air);
    } else if (mState==MotionState::Crashed) return 1;
    else {
        bool blocked=u.HasState(UNITSTATE_Immobile) || u.mUnitVariable.mUnknown04[2] ||
                     u.HasState(UNITSTATE_InLinkup);
        if (bp.mAir.mCanFly) {
            if (blocked) {
                SetHorizontalMotion(HorizontalMotion::Stopped);
                return 1;
            }
            AdvanceAir(pose);
        } else if (blocked || u.HasState(UNITSTATE_InKnockback)) {
            SetMoving(!u.IsDead() && ApplyNavigation(pose));
        } else {
            if (mVelocity.x*mVelocity.x+mVelocity.y*mVelocity.y+mVelocity.z*mVelocity.z>1e-6f) {
                UpdateTravelLayer();
                UpdateUnitTerrain(u,pose.position);
            }
            auto type=u.mUnitVariable.mMovement;
            if (type==RULEUMT_Hover) AdvanceHover(pose);
            else if (type==RULEUMT_Jump) AdvanceJump(pose);
            else if (u.mVariable.mLayer==LAYER_Land || u.mVariable.mLayer==LAYER_Seabed)
                AdvanceLand(pose);
            else AdvanceWater(pose);
        }
    }
    SubmitPose(pose,interval);
    return 1;
}
} // namespace Moho
