#include "circle_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"

namespace circle {
using namespace Moho;
inline Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory group[2];
    bool parallel=false;
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"TARGETCHASER")) return group[0];
        Check(!std::strcmp(key,"PARALLELBUILDER"));
        return group[parallel];
    }
};
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } nav;
    occupancy::Spatial terrain;
    Rules rules;
    RUnitBlueprint bp{"air",&rules};
    RWeaponBlueprint spec{"gun",&rules};
    Sim sim;
    CRandomStream rng;
    Unit u{&sim},enemy{&sim};
    CUnitCommandQueue queue{&u};
    CAiAttackerImpl attacker;
    UnitWeapon* gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
    Native() {
        sim.mRules=&rules;sim.mMap=&terrain.map;sim.mRandom=&rng;
        u.mConstant.mBlueprint=enemy.mConstant.mBlueprint=&bp;
        rules.group[1].mSet.Add(0);
        u.mArmy=&army;u.mCommandQueue=&queue;
        spec.mMaxHeightDiff=1.f;
        attacker.mUnit=&u;
        gun->InitializeAim(u,spec,nullptr,0);
    }
    void Test(const Data& t) {
        terrain.Begin(t.terrain);
        rng.mTwister.Seed(t.seed);sim.mTick=int(t.tick);
        rules.parallel=t.parallel;
        sim.mPhysConstants->mGravity=V(t.gravity);
        u.mVariable.mTransform28.position=t.position;
        u.mUnitVariable.mUnknown20=(t.building?1LL<<UNITSTATE_Building:0)|
                                     (t.repair?1LL<<UNITSTATE_Repairing:0);
        u.mBuildTarget.Set(t.hasBuilder?&enemy:nullptr);
        u.mAttacker=t.attacker?&attacker:nullptr;
        gun->mEnabled=t.enabled;gun->mFlags7C=127;gun->mAttributes.SetMaxRadius(t.reach);
        enemy.mVariable.mTransform28.position=enemy.mVariable.mTransform44.position=t.center;
        enemy.mVariable.mLayer=LAYER_Land;enemy.mUnknown9AF=t.airborne;
        enemy.mNavigationAgent=t.agent?&nav:nullptr;nav.mRadius=t.radius;nav.mPositionFlags=t.mobile;
        auto& air=bp.mAir;
        air.mCirclingDirChange=t.change;air.mCirclingOrientTowardsTarget=t.orient;
        air.mBankForward=t.forward;air.mBankFactor=t.bank;air.mStartTurnDistance=t.start;
        air.mCirclingElevationChangeRatio=t.changeRatio;air.mCirclingFlightChangeFrequency=t.frequency;
        air.mCirclingRadiusChangeMinRatio=t.low;air.mCirclingRadiusChangeMaxRatio=t.high;
        air.mCirclingRadiusVsAirMult=t.cross;air.mCirclingAirSpeed=t.pace;air.mMaxAirspeed=t.cruise;
        bp.mPhysics.mAttackElevation=t.attackHeight;bp.mPhysics.mElevation=t.elevation;
        SCommandTarget target;
        target.mType=t.kind;target.mEntity.Set(t.kind==1?&enemy:nullptr);target.mPosition=t.center;
        CUnitMotion m(u);
        m.mFlightTimer=int(t.expiry);m.mDestination=t.goal;
        m.mCircleReverse=t.turnLeft;m.mCircleElevation=t.offset;m.mCircleRadiusScale=t.initial;
        m.mVerticalOffset=t.altitude;m.mPriorAirVelocity=V(t.prior);
        SPhysBody body(sim.mPhysConstants.get(),{});
        body.mVelocity=V(t.velocity);
        auto& q=t.rotation;body.mRotation={q.w,q.x,q.y,q.z};
        FlightSteering out;
        Vector3 velocity{};
        m.CircleTarget(body,out,velocity,target);
        Show(m.mCircleReverse);Show(Bits(m.mCircleElevation));Show(Bits(m.mCircleRadiusScale));
        Show(m.mFlightTimer);Show(rng.mTwister.mIndex);
        for (auto p:{velocity,out.up,out.forward}) { Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z)); }
        Dynamics f(t.i);
        air.mWinged=f.wing;air.mHoverOverAttack=f.hoverAttack;
        u.mUnitVariable.mUnknown20|=f.States();
        if (f.attack) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MakingAttackRun;
        u.mVariable.mTransform28.rotation=body.mRotation;
        for (U j=0;j<3;++j) u.GetAttributes().mValues[4+j]=f.attr[j];
        air.mKMove=f.gain[0];air.mKMoveDamping=f.gain[1];
        air.mKLift=f.gain[2];air.mKLiftDamping=f.gain[3];
        air.mKTurn=f.gain[4];air.mKTurnDamping=f.gain[5];
        air.mKRoll=f.gain[6];air.mKRollDamping=f.gain[7];
        air.mLiftFactor=t.lift;air.mTurnSpeed=t.turn;air.mCombatTurnSpeed=t.combat;
        air.mTightTurnMultiplier=t.tight;air.mCirclingTurnMult=3;
        u.mGuardState->goalMargin=t.top;u.GetAttributes().mValues[1]=t.height;
        bp.mPhysics.mWobbleFactor=f.wobble;bp.mPhysics.mWobbleSpeed=f.rate;
        m.mFlightMode=t.mode;m.mCarrierApproach=static_cast<unsigned char>(t.approach);
        m.mUnknown5C=t.landing;m.mSurface=t.surface;m.mRandomElevationOffset=t.offset;
        m.mHorizontal=f.stopped ? HorizontalMotion::Stopped:HorizontalMotion::Cruise;
        body.mMass=f.mass;body.mInverseInertia=V(f.inertia);body.mAngularMomentum=V(f.spin);
        m.mNormalOffsetD8=V(f.sway);m.mWobbleVelocity=V(f.swayVelocity);m.mWobbleTarget=V(f.swayTarget);
        auto force=m.AirForces(body,V(t.difference),V(t.direction),V(t.facing),V(t.arrival),target);
        Show(m.mFlightTimer);Show(rng.mTwister.mIndex);
        for (auto p:{force.force,force.torque,m.mNormalOffsetD8,m.mWobbleVelocity,m.mWobbleTarget,
                     m.mAirForce,m.mAngularMomentum,m.mRequestedForce}) {
            Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        }
        auto angular=MotionRotationVector(body.mRotation);
        Show(Bits(angular.x));Show(Bits(angular.y));Show(Bits(angular.z));
        if (t.kind) {
            if (t.airborne) enemy.mVariable.mLayer=LAYER_Air;
            Show(Bits(m.AttackAltitude(t.goal-t.position,target)));
        }
    }
};
} // namespace circle
int main(int argc,char** argv) {
    return circle::RunCases<circle::Native>(argc,argv);
}
