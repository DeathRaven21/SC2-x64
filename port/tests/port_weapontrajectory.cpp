#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weapontrajectory_fixture.h"

namespace trajectory {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
static void Test(HeightMap& heights,const Case& d) {
    Spec spec;
    RWeaponBlueprint bp{"trajectory",&spec};
    bp.mValidateFiringTrajectory=d.enabled;
    bp.mBallisticArc=ERuleBPWeaponBallisticArc(d.arc);
    bp.mHeadingArcCenter=d.center;
    bp.mHeadingArcRange=d.range;
    bp.mMuzzleVelocity=d.speed;
    bp.mMuzzleVelocityReduceDistance=d.reduce;
    bp.mMinRadius=d.min;
    bp.mMaxRadius=d.max;
    bp.mMaxHeightDiff=d.height;
    bp.mInitiallyDisabled=d.disabled;
    bp.mFiringRandomness=d.randomness;
    STIMap map{heights};
    Sim sim;
    sim.mMap=&map;
    sim.mPhysConstants->mGravity.y=d.gravity;
    Unit owner;
    owner.mSim=&sim;
    owner.mVariable.mTransform28={{d.w,0,d.y,0},d.from};
    owner.mVariable.mTransform44.position=d.previous;
    owner.mPendingCoords.position=d.pending;
    CUnitMotion motion(owner);
    motion.mVelocity=d.velocity;
    if (d.motion) owner.mUnitMotion=&motion;
    Entity e;
    e.mVariable.mTransform28.position=d.target;
    e.mVariable.mTransform44.position=d.target-d.delta;
    UnitWeapon w;
    w.InitializeAim(owner,bp,nullptr,int(d.i));
    if (w.mSim!=&sim || !w.mAimReady || w.mAimLabel!="Default" || w.mEnabled==d.disabled ||
        w.mIndex!=int(d.i) || w.mTrajectoryClear==d.enabled || w.mHasFiringSolution) std::abort();
    w.mAttributes.mOffset=d.offset;
    w.SetAimLabel(d.label);
    w.SetAimLabel(nullptr);
    std::printf("[%s]",w.AimLabel().c_str());
    floats::Print(w.mFiringRandomness);
    w.mAimCounter=40;
    w.ResetAimCounter();
    for (U j=0;j<d.i%5;++j) w.IncrementAimCounter();
    Show(w.mAimCounter);
    w.SetAim(d.direction,d.speed);
    w.mAimReady=false;
    w.mHasFiringSolution=d.solution;
    w.mAimBone=d.bone;
    w.mTrajectoryClear=d.clear;
    floats::Print(w.mAimDirection);
    floats::Print(w.mAimSpeed);
    floats::Print(w.AimPosition());
    float distance=d.saved;
    Show(w.RangeCheck(d.target));
    Show(w.RangeCheck(d.target,&distance));
    floats::Print(distance);
    Show(w.ValidateTrajectory(d.target));
    Show(w.mTrajectoryClear);
    Show(w.UpdateTrajectory(true));
    w.mTarget=CAiTarget(d.target);
    Show(w.UpdateTrajectory(false));
    Show(w.UpdateTrajectory(true));
    w.mTarget.mType=AITARGET_Entity;
    w.mTarget.mEntity.Set(&e);
    Show(w.ValidateTrajectory(w.mTarget));
    Show(w.ValidateTrajectory(e));
    Show(w.mTrajectoryClear);
    Show(w.UpdateTrajectory(true));
}
} // namespace trajectory

int main(int argc,char** argv) {
    return trajectory::Run<Moho::HeightMap>(argc,argv,trajectory::Test);
}
