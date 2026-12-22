#include "childplan_native.h"
#include "airplan_fixture.h"
#include "../src/moho/PlatoonTeleport.h"
#include "../src/moho/PlatoonTransportAttack.h"
#include "../src/moho/PlatoonTransportTask.h"
#include "../src/moho/PlatoonUnitAbility.h"

namespace commandplan {
struct Maneuvers {
    inline static std::unique_ptr<Unit> passenger;
    static constexpr size_t Count=5;
    static std::array<RType*,Count> Describe() {
        passenger=std::make_unique<Unit>();
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonTransportAttackTask>(),
            bptest::Describe<PlatoonTransportTask>(),
            bptest::Describe<PlatoonUseTeleportTask>(),
            bptest::Describe<PlatoonTeleporterResetTask>(),
            bptest::Describe<PlatoonUseAbilityTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        return types;
    }
    template<class A> static void Bind(A& a) { rootplan::Context::Bind(a,passenger.get()); }
    static void Finish() { passenger.reset(); }
    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        auto point=[&](gpg::Vector3& v,U i) {
            slot(v.x,Number(d,i));
            slot(v.y,Number(d,i+1));
            slot(v.z,Number(d,i+2));
        };
        if (d.Kind()==0) {
            auto& t=dynamic_cast<PlatoonTransportAttackTask&>(child);
            slot(t.mMoving,d.Flag(5));
            point(t.mGoal,0);
            slot(t.mSearchRadius,Number(d,3));
        } else if (d.Kind()==1) {
            auto& t=dynamic_cast<PlatoonTransportTask&>(child);
            point(t.mGoal,0);
            point(t.mPickup,3);
            point(t.mBase,6);
            slot(t.mApproaching,d.Flag(4));
            slot(t.mFlag65,d.Flag(5));
            slot(t.mLoading,d.Flag(6));
            slot(t.mFlying,d.Flag(7));
            slot(t.mSaved12F,d.Flag(8));
            slot(t.mTimeout,Number(d,9));
            slot(t.mElapsed,Number(d,10));
            auto& members=t.mPassengers.mMembers;
            if (!slot.check && d.Flag(1)) t.mPassengers.Insert(passenger.get());
            else if (d.Flag(1)) Require(members.size()==1 && members[0]==passenger.get());
            else Require(members.empty());
        } else if (d.Kind()==2) {
            auto& t=dynamic_cast<PlatoonUseTeleportTask&>(child);
            point(t.mGoal,0);
            link(t.mGate,0);
            if (auto* gate=t.mGate.Get()) gate->mVariable.mUnknown115=true;
            slot(t.mSquad,ESquadClass(d.i/5%6));
            slot(t.mSaved12F,d.Flag(4));
            slot(t.mApproaching,d.Flag(5));
            slot(t.mLoading,d.Flag(6));
        } else if (d.Kind()==3) {
            link(dynamic_cast<PlatoonTeleporterResetTask&>(child).mGate,0);
        } else {
            auto& t=dynamic_cast<PlatoonUseAbilityTask&>(child);
            link(t.mUnit,1);
            slot(t.mAbility,d.Id(0));
            auto& set=t.mTargets.mSet;
            U bit=d.i/5%31;
            if (slot.check) Require(set.mWords.size()==1 && set.mWords[0]==(1u<<bit));
            else set.Add(bit);
            slot(t.mRadius,int(d.i%257)-93);
            slot(t.mThreshold,0xa3000000u+d.i);
            slot(t.mComparison,int(d.Flag(5)));
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Maneuvers,commandplan::Maneuvers>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1280,"travelplan64.tmp");
}
