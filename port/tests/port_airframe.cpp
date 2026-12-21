#include "airframe_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationIndex.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitTerrain.h"
extern "C" {
#include <lua.h>
}

namespace airframe {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory group[2];
    bool cargo=false;
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"TARGETCHASER")) return group[0];
        Check(!std::strcmp(key,"TRANSPORTATION"));
        return group[cargo];
    }
};
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : NavigationPlanner {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    CRandomStream rng;
    Sim sim;
    occupancy::Spatial space;
    RUnitBlueprint bp{"plane",&rules};
    RWeaponBlueprint spec{"cannon",&rules};
    std::uint8_t cells[16*16]{};
    PathGrid cost{16,16,{},cells};
    PathGrids grids;
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@airframe"));
        SIM_RegisterVariables();
        sim.mRules=&rules;sim.mRandom=&rng;sim.mLua=L;
        sim.mMap=&space.map;sim.mOccupancy=&space.view;sim.mGroupPlanner=this;
        rules.group[1].mSet.Add(0);
        grids.costs.push_back(&cost);sim.mPathGrids=&grids;sim.mWaterChecks=false;
        spec.mMaxHeightDiff=1;
    }

    void Test(const Sample& t) {
        rng.mTwister.Seed(t.seed);rules.cargo=t.transport;
        dynamic_cast<TSimConVar<float>&>(*CSimConCommand::Find("AirLookAheadMult")).Get(sim)=t.look;
        space.Begin(t);
        bp.mFootprint=space.main;bp.mAltFootprint=space.alternate;
        bp.mPhysics.mMotionType=RULEUMT_Air;
        bp.mPhysics.mElevation=t.elevation;
        bp.mPhysics.mWobbleSpeed=t.rate;bp.mPhysics.mWobbleFactor=.1f;
        auto& air=bp.mAir;
        air.mCanFly=true;air.mWinged=t.wing;air.mStartTurnDistance=t.start;
        air.mLiftFactor=t.lift;air.mMaxAirspeed=t.cap;air.mTurnSpeed=t.rate;
        air.mBankFactor=.625f;air.mTransportHoverHeight=t.hover?.75f:0;

        std::memset(cells,t.blockedSite ? 255:1,sizeof(cells));
        if (t.index%3==1) cells[5*16+6]=1;
        air.mAutoLandTime=t.automatic?.15f:0;
        air.mBreakOffTrigger=1.75f;air.mBreakOffDistance=4.f;
        air.mMinAirspeed=t.cap*.25f;air.mSustainedTurnThreshold=.25f;
        bp.mPhysics.mAttackElevation=1.5f;
        auto& physics=*sim.mPhysConstants;
        physics.mGravity=t.gravity;
        Unit u(&sim);
        lua_getglobal(L,"actor");Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        u.mArmy=&army;u.mConstant.mBlueprint=&bp;
        u.mVariable.mUnknown115=t.dead;u.mVariable.mLayer=ELayer(t.layer);
        u.mUnitVariable.mMovement=RULEUMT_Air;
        u.mUnitVariable.mUnknown20=t.hover ? 1LL<<UNITSTATE_TransportLoading:0;
        u.mGuardState->goalMargin=t.cap;
        auto& attrs=u.GetAttributes().mValues;
        CAiAttackerImpl attacker;
        if (t.armed) {
            attacker.mUnit=&u;u.mAttacker=&attacker;
            auto& w=*attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
            w.InitializeAim(u,spec,nullptr,0);
            w.mEnabled=true;w.mFlags7C=t.restricted?0:127;w.mAttributes.SetMaxRadius(20);
            attacker.mDesired=SCommandTarget(t.point);
        }
        attrs[7]=attrs[8]=1;
        attrs[1]=t.elevation;attrs[2]=1.15f;attrs[4]=attrs[5]=attrs[6]=1;
        auto& pose=u.mVariable.mTransform28;
        std::memcpy(&pose,&t.pose,sizeof(pose));
        u.mVariable.mTransform44.position=t.previous;u.mVariable.mUnknown60=1;
        PhysBodyParameters params;
        std::memcpy(&params,t.params,sizeof(params));
        u.mBody=std::make_unique<SPhysBody>(&physics,params);
        auto& body=*u.mBody;
        body.mVelocity=t.bodyVelocity;body.mAngularMomentum=t.angular;

        auto group=std::make_shared<NavigationGroup>();
        Agent a;
        if (t.formation) {
            group->mFlags=1;group->mPlacementFlags=t.index&1;
            group->mState.mSlots.resize(1);
            auto& slot=group->mState.mSlots.front();
            slot.mPrevious={t.goal.x+2,t.goal.z-1};
            slot.mGoal={t.goal.x-.25f,t.goal.z+1.25f};
            slot.mFlags35=1;
            a.mGroup=group;
        }
        a.mFlagsA0=1;a.mRadius=.75f;a.mFlags=t.through;
        a.mUnknown28=t.index%10==1 ? 3:0;
        a.mCurrentHeading=t.heading;a.mPosition={pose.position.x,0,pose.position.z};
        a.mDisplacement={t.drift.x,t.drift.z};a.mSteering.mFlags21=1;
        ChangeAgentLayer(a,NavigationLayer(ELayer(t.layer)));
        u.mNavigationAgent=&a;
        CUnitMotion m(u);
        u.mUnitMotion=&m;
        m.mVelocity=t.velocity;m.mPreviousVelocity=t.previous;
        m.mDestination=t.goal;m.mDirection=t.direction;
        m.mTargetLayer=ELayer(t.target);m.mFlightMode=t.mode;
        m.mSurface=2;m.mUnknown5C=t.landing;m.mRandomElevationOffset=t.offset;
        m.mVertical=VerticalMotion(t.vertical);m.mTurn=TurnMotion(t.turn);
        m.mHorizontal=HorizontalMotion(t.stopped);m.mCarrierApproach=t.approach;
        for (U j=0;j<5;++j) {
            sim.mTick=t.tick+j;
            Check(m.Tick()==1);
            u.ApplyPending();
            Show(U(u.mVariable.mLayer));Show(U(u.mUnitVariable.mUnknown20));
            Show(U(u.mUnitVariable.mUnknown20>>32));Show(m.mFlightTimer);Show(m.mTurnTicks);
            Show(U(m.mState));Show(U(m.mTargetLayer));Show(U(m.mHorizontal));Show(U(m.mVertical));
            Show(U(m.mTurn));Show(m.mFlightMode);Show(m.mLastIdleTick);Show(rng.mTwister.mIndex);
            Dump(&pose,7);Dump(&body.mPosition,3);Dump(&body.mRotation,4);
            Dump(&body.mVelocity,3);Dump(&body.mAngularMomentum,3);
            Dump(&m.mDestination,3);Dump(&m.mDirection,3);
            for (auto f:{m.mVerticalOffset,m.mSurface,m.mTargetAltitude}) Show(Bits(f));
            for (auto v:{m.mPriorAirVelocity,m.mAirForce,m.mAngularMomentum,m.mRequestedForce}) Dump(&v,3);
            Dump(&a.mPosition.x,1);Dump(&a.mPosition.z,1);Dump(&a.mCell,1);
            Dump(&a.mDirection,2);Dump(&a.mCurrentHeading,1);
            std::putchar('|');
            if (m.mState==MotionState::Ballistic) break;
        }
        u.mAttacker=nullptr;
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf(" [%s]",lua_tostring(L,-1));lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
    }
};
} // namespace airframe
int main(int argc,char** argv) { return airframe::Cases<airframe::Native>(argc,argv); }