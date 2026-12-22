#include "childplan_native.h"
#include "airplan_fixture.h"
#include "../src/moho/PlatoonHunt.h"
#include "../src/moho/PlatoonLandAttack.h"
#include "../src/moho/PlatoonNavalAttack.h"

namespace commandplan {
struct Surface {
    static constexpr size_t Count=4;
    static std::array<RType*,Count> Describe() {
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonHuntTask>(),
            bptest::Describe<PlatoonNavalHuntTask>(),
            bptest::Describe<PlatoonLandAttackTask>(),
            bptest::Describe<PlatoonNavalAttackTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        return types;
    }
    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        auto point=[&](gpg::Vector3& v,U i) {
            slot(v.x,Number(d,i));
            slot(v.y,Number(d,i+1));
            slot(v.z,Number(d,i+2));
        };
        if (d.Kind()<2) {
            auto& t=dynamic_cast<PlatoonHuntTask&>(child);
            slot(t.mMoving,d.Flag(5));
            point(t.mGoal,0);
            slot(t.mSearchRadius,Number(d,3));
            return;
        }
        auto attack=[&](auto& t) {
            point(t.mGoal,0);
            point(t.mPrevious,3);
            slot(t.mNames,Names(d));
            slot(t.mMoving,d.Flag(5));
            slot(t.mSearchRadius,Number(d,6));
        };
        if (d.Kind()==2) {
            auto& t=dynamic_cast<PlatoonLandAttackTask&>(child);
            attack(t);
            U count=d.i/4%11;
            if (slot.check) Require(t.mRoute.size()==count);
            else t.mRoute.resize(count);
            for (U i=0;i<count;++i) point(t.mRoute[i],10+3*i);
            link(t.mTarget,0);
            slot(t.mTravelTime,Number(d,7));
            slot(t.mMergeTime,Number(d,8));
            slot(t.mTargetTime,Number(d,9));
        } else {
            auto& t=dynamic_cast<PlatoonNavalAttackTask&>(child);
            attack(t);
            slot(t.mCarrierTime,Number(d,7));
            slot(t.mMaxRange,Number(d,8));
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Surface>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1024,"surfaceplan64.tmp");
}
