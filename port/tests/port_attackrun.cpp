#include "attackrun_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace attackrun {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    occupancy::Spatial terrain;
    CRandomStream rng;
    Sim sim;
    RUnitBlueprint bp{"air",&spec},enemy{"goal",&spec};
    Unit unit{&sim},other{&sim};
    CUnitMotion motion{unit},flight{other};
    SCommandTarget target;
    Native() {
        sim.mMap=&terrain.map;sim.mRandom=&rng;
        unit.mArmy=&army;unit.mConstant.mBlueprint=&bp;other.mConstant.mBlueprint=&enemy;
        other.mBody=std::make_unique<SPhysBody>(sim.mPhysConstants.get(),PhysBodyParameters{});
        other.mBody->mAngularMomentum={0,.875f,0};
        other.mUnitMotion=&flight;other.mVariable.mUnknown60=1;
        flight.mVelocity={.0625f,0,-.09375f};
    }
    void Begin(const Sample& t) {
        terrain.Begin(t.map);Check(terrain.map.SetPlayableArea({2,1,14,15}));
        rng.mTwister.Seed(t.seed);army.mVariable.mUnknown10C=t.full;
        unit.mVariable.mTransform28.position=t.position;unit.mUnitVariable.mUnknown20=0;
        other.mVariable.mTransform28={{1,0,0,0},t.goal};
        other.mPendingCoords=other.mVariable.mTransform28;
        enemy.mSizeY=t.hullHeight;
        other.mVariable.mTransform44.position=t.before;
        other.mVariable.mLayer=t.air?LAYER_Air:LAYER_Land;
        other.mUnitVariable.mMovement=t.air?RULEUMT_Air:RULEUMT_Land;
        auto& a=bp.mAir;
        a.mMaxAirspeed=t.speed;a.mMinAirspeed=t.minimum;
        a.mBreakOffTrigger=t.trigger;a.mBreakOffDistance=t.retreat;
        a.mPredictAheadForBombDrop=t.ahead;a.mBreakOffIfNearNewTarget=t.nearby;
        a.mSustainedTurnThreshold=t.threshold;a.mRandomBreakOffDistanceMult=t.randomDistance;
        a.mRandomMinChangeCombatStateTime=t.combatLow;a.mRandomMaxChangeCombatStateTime=t.combatHigh;
        bp.mPhysics.mAttackElevation=t.lowHeight;bp.mPhysics.mElevation=t.highHeight;
        enemy.mPhysics.mElevation=t.lowHeight*float(1+t.i%8);
        auto& values=unit.GetAttributes().mValues;
        values[2]=t.factor;values[7]=t.close;values[8]=t.away;
        motion.mFlightTimer=t.timer;motion.mTurnTicks=t.turns;motion.mFlightMode=t.mode;
        target.mType=t.kind;target.mEntity.Set(t.kind==1?&other:nullptr);
        target.mPosition=t.goal;target.mMobile=t.lead;
    }
    void Run(U tick,Vector3 forward,Vector3& goal) {
        sim.mTick=tick;
        motion.PlanAttackRun(forward,target,goal);
        Show(motion.mFlightMode);Show(motion.mFlightTimer);Show(motion.mTurnTicks);
        Show(U(unit.mUnitVariable.mUnknown20>>32));Show(rng.mTwister.mIndex);
    }
    void End() { target.mEntity.Set(nullptr); }
};
} // namespace attackrun

int main(int argc,char** argv) {
    return attackrun::Cases<attackrun::Native>(argc,argv);
}
