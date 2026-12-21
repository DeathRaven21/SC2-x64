#include "projectile_sweep.h"
#include "projstep_fixture.h"

namespace projsweep {
struct Native : NativeWorld {
    void State() {
        for (auto v:{shot.mVariable.mUnknown0C,shot.mPendingVelocity,shot.mRotationalVelocity,shot.mVelocity})
            for (U j=0;j<3;++j) Print(v[j]);
        auto q=shot.mPendingCoords.rotation;
        for (float f:{q.w,q.x,q.y,q.z}) Print(f);
        for (U j=0;j<3;++j) Print(shot.mPendingCoords.position[j]);
        Print(shot.mPendingScale);Print(shot.mBounceCount);
        Print(U(shot.mHasPendingVelocity));Print(U(shot.mTrackTarget));
        Print(shot.mLastTick);Print(U(sim.mDirty.mPrev==&shot.mDirty));
        Show();
    }
    void Step(const Scene& s) {
        Configure(s);
        Frame v(s);
        sim.mTick=int(v.tick);
        shot.mVariable.mTransform28.rotation={v.w,v.x,v.y,v.z};
        shot.mVariable.mUnknown0C=v.scale;shot.mScaleVelocity=v.change;
        shot.mVelocity=v.velocity;shot.mPendingVelocity=v.pending;
        shot.mGravity=v.gravity;shot.mRotationalVelocity=v.spin;
        shot.mBounceVelDamp=v.damping;shot.mAcceleration=v.accel;
        shot.mMaxSpeed=v.speed;shot.mTurnRate=v.rate;
        shot.mExpirationTick=int(v.expiration);shot.mBounceCount=int(v.prior);shot.mBounces=int(v.limit);
        shot.mHasPendingVelocity=v.stored;shot.mStayUnderwater=v.hold;
        shot.mStayUpright=v.upright;shot.mTrackTarget=v.track;shot.mVelocityAlign=v.align;
        if (v.track) {
            shot.mTarget.mType=v.lost ? STITARGET_None:STITARGET_Position;
            shot.mTarget.mEntity.Set(nullptr);shot.mTarget.mPosition=s.other;
            shot.mAttributes.mMaxZigZag=0;
        }
        Print(shot.Execute());
        State();
        if (shot.mImpactTime!=-1 || int(v.prior)!=shot.mBounceCount) {
            shot.mVariable.mTransform28=shot.mPendingCoords;
            ++sim.mTick;
            Print(shot.Execute());
            State();
        }
    }
};
} // namespace projsweep
int main(int argc,char** argv) { return projsweep::Cases<projsweep::Native>(argc,argv); }
