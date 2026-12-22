#pragma once
#include "navadvance_fixture.h"
#include "../src/moho/NavigationSteer.h"

namespace navadvance {
using namespace Moho;
struct Native : NavigationAgent {
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    explicit Native(const Frame& d) {
        auto& s=mSteering;
        s.mMaxSpeed=d.max;s.mBrake=d.brake;s.mTurnRate=d.rate;s.mAccel=d.accel;
        mPosition={d.x,4.5f,d.z};mCell={d.p.x,d.p.z};
        mUnknown28=d.state;mDirection={-.6f,.8f};mCurrentHeading=d.heading;
        mHeading=d.target;mUnknown24=d.turnDelta;mRadius=d.body;
        s.mSpeed=d.speed;s.mFlags21=d.flags21;mMotionFlags=d.flags40;
        mFlags=d.flags54;mFlagsA8=d.groupSkip;s.mUnknown55=d.through;s.mFlags80=7;
        s.mGoal={d.goal[0],d.goal[1]};mUnknown6C=d.radius;
        s.mVelocity={d.vx,d.vz};s.mUnknownE8={d.px,d.pz};
        mUnknownDC=d.multiplier;mFacingX=d.fx;mFacingZ=d.fz;mUnknown50=d.turnDistance;
        mFlagsD8=d.pushFlag;mUnknownF0=d.contacts;
        mDisplacement={d.initial,d.delta};
        s.mFlags4D=d.direct;
        if (d.hasGroup) mGroup=group;
        s.mGroupIndex=1;
        group->mPlacementFlags=d.placement;
        group->mState.mHeading=-d.heading;
        group->mState.mSlots.resize(2);
        auto& slot=group->mState.mSlots[1];
        slot.mAgent=this;slot.mFlags35=d.useSlot;slot.mUnknown2C=d.scale;
        slot.mPrevious={d.x-2.f,d.z+1.f};
        slot.mGoal={d.x+d.delta,d.z-d.initial};
    }
    void Point(const Frame& d) {
        for (bool away:{false,true}) {
            SCoordsVec2 v{d.vx,d.vz};
            AddPointVelocity(*this,v,{d.goal[0],d.goal[1]},away);
            Put(v.x);Put(v.z);
        }
    }
    void Advance(const Frame& d) {
        auto& s=mSteering;
        Log(AdvanceNavigationAgent(*this,d.dt));
        Log(mUnknown28);Put(mUnknown24);Put(mDirection.x);Put(mDirection.z);
        Put(mCurrentHeading);Put(mHeading);Put(s.mSpeed);Put(mFacingX);Put(mFacingZ);
        Put(s.mDistanceSquared);Put(mDisplacement.x);Put(mDisplacement.z);
        Put(s.mVelocity.x);Put(s.mVelocity.z);Put(mUnknownDC);Put(s.mUnknownE8.x);Put(s.mUnknownE8.z);
        Log(s.mUnknown55);Log(mUnknown56);Log(s.mFlags80);Log(mFlagsD8);
    }
};
} // namespace navadvance
