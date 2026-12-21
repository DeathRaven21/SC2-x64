#include "motionwater_fixture.h"
#include "motion_terrain_native.h"

namespace motionwater {
struct WaterDriver : Native {
    void Begin(const Trial& t) {
        Native::Begin(t);
        auto& p=bp.mPhysics;
        p.mRollDamping=t.rollDamping;
        p.mRollStability=t.rollStability;
        p.mLayerChangeOffsetHeight=t.crossing;
        p.mLayerTransitionDuration=t.duration;
        unit.mVariable.mTransform28=pose;
        unit.mVariable.mLayer=Moho::ELayer(t.layer);
        unit.mUnitVariable.mUnknown20=t.states;
        motion.mSurfaceOffset=t.depth;
        motion.mDiveSpeed=t.dive;
        motion.mDiveTilt=t.tilt;
        motion.mRollVelocity=t.derivative;
        motion.mVelocity=t.speed;
        motion.mTransitionTick=0;
        motion.mTransitionStart=motion.mTransitionEnd={};
    }
    void Layer() { motion.UpdateTravelLayer(); }
    void Water() { motion.ConformToWater(pose); }
    void Trace() {
        Word(unsigned(unit.mVariable.mLayer));Word(motion.mUnknown90);
        Block(&motion.mTransitionTick,1);
        Block(&motion.mTransitionStart,7);Block(&motion.mTransitionEnd,7);
        Block(&motion.mGroundHeight,1);
        Point(motion.mGroundNormal);Point(motion.mRoll);
        Point(motion.mRollVelocity);Point(motion.mDiveTilt);
        Block(&pose,7);
    }
};
} // namespace motionwater
int main(int argc,char** argv) {
    return motionwater::Cases<motionwater::WaterDriver>(argc>1 ? std::atoi(argv[1]):4096);
}
