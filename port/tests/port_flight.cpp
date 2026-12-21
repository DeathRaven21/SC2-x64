#include "flight_fixture.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace flight {
using namespace Moho;
inline gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 9; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory categories[2];
    bool chaser=false;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"TARGETCHASER"));Show(123);
        return categories[chaser];
    }
};
struct Transport : IAiTransport {
    Unit cargo;
    bool loaded=false;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool all) override {
        Check(!all);Show(234);
        UnitSet units;
        if (loaded) units.Insert(&cargo);
        return units;
    }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Native {
    Rules rules;
    Transport transport;
    RUnitBlueprint bp{"air",&rules};
    Sim sim;
    Native() {
        sim.mRules=&rules;rules.categories[1].mSet.Add(9);
    }
    void Test(const Trial& t) {
        rules.chaser=t.chaser;
        sim.mPhysConstants->mGravity=V(t.gravity);
        Unit u(&sim);
        u.mConstant.mBlueprint=&bp;
        transport.loaded=t.loaded;
        if (t.hasTransport) u.mTransport=&transport;
        if (t.busy) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_TransportLoading;
        u.GetAttributes().mValues[1]=t.height;
        u.mGuardState->goalMargin=t.top;
        auto& air=bp.mAir;
        air.mTransportHoverHeight=t.hover;
        air.mKMove=t.move;air.mKMoveDamping=t.damping;air.mLiftFactor=t.lift;
        air.mBankForward=t.forward;air.mBankFactor=t.bank;
        bp.mPhysics.mElevation=t.elevation;
        CUnitMotion m(u);
        m.mTargetAltitude=t.requested;m.mSurface=t.surface;m.mVerticalOffset=t.altitude;
        m.mUnknown5C=t.landing;m.mCarrierApproach=static_cast<unsigned char>(t.approach);
        m.mRandomElevationOffset=t.offset;m.mPriorAirVelocity=V(t.prior);
        Show(m.TransportHover());Show(m.LandingMode());Show(Bits(m.FlightElevation()));
        Show(Bits(m.FlightLift(t.limit,t.scale)));Show(Bits(m.FlightMoveGain(V(t.velocity))));
        SPhysBody body(sim.mPhysConstants.get(),{});
        body.mVelocity=V(t.velocity);
        auto& q=t.rotation;
        body.mRotation={q.w,q.x,q.y,q.z};
        FlightSteering steering;
        m.BankAircraft(body,V(t.direction),steering);
        for (auto p:{steering.motion,steering.up,steering.forward}) {
            Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        }
        struct Agent : NavigationAgent {
            void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
        } agent;
        agent.mDisplacement={t.delta.x,t.delta.z};
        if (t.agent) u.mNavigationAgent=&agent;
        if (t.guard) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Guarding;
        if (t.attack) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MakingAttackRun;
        if (t.descending) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MovingDown;
        u.mVariable.mTransform28.rotation=body.mRotation;
        air.mStartTurnDistance=t.start;air.mTurnSpeed=t.turn;
        air.mCombatTurnSpeed=t.combat;air.mTightTurnMultiplier=t.tight;
        m.mFlightMode=t.mode;
        auto velocity=V(t.velocity);
        float gain=t.gain;
        m.SteerWinged(V(t.facing),V(t.difference),V(t.direction),V(t.arrival),
                      steering,velocity,gain);
        for (auto p:{steering.up,steering.forward,velocity}) {
            Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        }
        Show(Bits(gain));
    }
};
} // namespace flight
int main(int argc,char** argv) {
    return flight::Run<flight::Native>(argc,argv);
}
