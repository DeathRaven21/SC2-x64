#include "childplan_native.h"
#include "airplan_fixture.h"
#include "../src/moho/PlatoonAirAttack.h"
#include "../src/moho/PlatoonCarrierBuild.h"

namespace commandplan {
struct AirPlans {
    static constexpr size_t Count=2;
    static std::array<RType*,Count> Describe() {
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonAirAttackTask>(),
            bptest::Describe<PlatoonCarrierBuildTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        return types;
    }
    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        if (d.Kind()) {
            link(dynamic_cast<PlatoonCarrierBuildTask&>(child).mCarrier,0);
            return;
        }
        auto& t=dynamic_cast<PlatoonAirAttackTask&>(child);
        link(t.mTarget,0);
        slot(t.mGoal.x,Number(d,0));
        slot(t.mGoal.y,Number(d,1));
        slot(t.mGoal.z,Number(d,2));
        slot(t.mPrevious.x,Number(d,3));
        slot(t.mPrevious.y,Number(d,4));
        slot(t.mPrevious.z,Number(d,5));
        slot(t.mNames,Names(d));
        slot(t.mMoving,d.Flag(5));
        slot(t.mSearchRadius,Number(d,6));
        slot(t.mMergeTime,Number(d,7));
        slot(t.mTravelTime,Number(d,8));
        slot(t.mTargetTime,Number(d,9));
        slot(t.mCarrierTime,Number(d,10));
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::AirPlans>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"airplan64.tmp");
}
