#include "motion_terrain_native.h"
#include "../src/moho/SimPrecision.h"
#include "motionsurface_fixture.h"

namespace motionsurface {
struct Driver final : Native {
    CRandomStream rng;
    void Init(const Sample& t) {
        Begin(t);
        rng=CRandomStream(t.seed);sim.mRandom=&rng;
        auto& physics=bp.mPhysics;
        physics.mRollDamping=t.rollDamping;physics.mRollStability=t.rollStability;
        physics.mBankingSlope=t.slope;physics.mMaxAcceleration=t.accel;
        physics.mWobbleFactor=t.wobble;physics.mWobbleSpeed=t.limit;
        physics.mDiveSurfaceSpeed=t.diveSpeed;
        bp.mInertiaTensorX=1.5f;bp.mInertiaTensorY=3;bp.mInertiaTensorZ=2.5f;
        unit.mVariable.mTransform28=pose;
        unit.mVariable.mLayer=ELayer(t.layer);
        unit.mVariable.mUnknown115=t.fall;
        unit.mUnitVariable.mUnknown20=t.states;
        motion.mSurfaceOffset=t.depth;
        motion.mVerticalOffset=t.altitude;
        motion.mJumpHeight=t.ceiling;
        motion.mVerticalSpeed=t.climb;
        motion.mDiveSpeed=t.dive;
        motion.mDiveTilt=t.tilt;
        motion.mRollVelocity=t.derivative;
        motion.mVelocity=t.speed;
        motion.mPreviousVelocity=t.prior;
        motion.mWobbleTarget=t.target;
        motion.mTargetLayer=ELayer(t.goal);
        motion.mVertical=(t.states&2048) ? VerticalMotion::Up:VerticalMotion::Down;
        agent.mPositionFlags=t.proceed;
        agent.mCurrentHeading=t.slope;
        agent.mPosition={7.25f,0,8.125f};
    }
    void Step(const Sample& t,U j) {
        sim.mTick=int(t.tick+j);
        if (t.jump) motion.AdvanceJump(pose);
        else if (t.hover) motion.AdvanceHover(pose);
        else motion.AdvanceWater(pose);
        Word(unit.mVariable.mLayer);Word(U(unit.mUnitVariable.mUnknown20));
        Word(U(motion.mState));Word(U(motion.mHorizontal));Word(U(motion.mVertical));
        Word(Bits(motion.mSurfaceOffset));Word(Bits(motion.mDiveSpeed));
        for (auto v:{motion.mVelocity,motion.mRoll,motion.mRollVelocity,motion.mNormalOffsetD8,
                     motion.mWobbleVelocity,motion.mWobbleTarget,motion.mDiveTilt,motion.mAngularMomentum})
            Block(&v,3);
        Block(&pose,7);Word(motion.mUnknown90);Word(U(rng.mTwister.mIndex));
        Word(Bits(motion.mJumpHeight));Word(Bits(motion.mVerticalSpeed));
        Word(Bits(motion.mVerticalOffset));Word(Bits(motion.mGroundHeight));
        unit.mVariable.mTransform28=pose;
    }
};
} // namespace motionsurface
int main(int argc,char** argv) {
    unsigned n=argc>1 ? std::atoi(argv[1]):4096;
    motionsurface::Run<motionsurface::Driver>(n);
    Moho::SimPrecision worker;
    motionsurface::Ascent<motionsurface::Driver>();
    return motionsurface::Run<motionsurface::Driver>(n);
}
