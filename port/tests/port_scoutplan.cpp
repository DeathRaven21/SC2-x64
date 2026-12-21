#include "childplan_native.h"
#include "../src/moho/PlatoonEngineer.h"
#include "../src/moho/PlatoonScout.h"

namespace commandplan {
struct Scouts {
    static constexpr size_t Count=3;
    static std::array<RType*,Count> Describe() {
        auto* engineer=bptest::Describe<PlatoonEngineerBuildTask>();
        auto* air=bptest::Describe<PlatoonAirScoutTask>();
        auto* land=bptest::Describe<PlatoonLandScoutTask>();
        Require(engineer->mSerLoadConstruct && !air->mSerLoadConstruct && !land->mSerLoadConstruct);
        return {engineer,air,land};
    }
    template<class Slot,class Link>
    static void Fields(PlatoonTask& task,Case d,Slot slot,Link link) {
        auto point=[&](Vector3& v,unsigned i) {
            slot(v.x,d.Scalar()+i);
            slot(v.y,-d.Scalar()+i*.25f);
            slot(v.z,d.Scalar()*2-i);
        };
        if (auto* t=dynamic_cast<PlatoonEngineerBuildTask*>(&task)) {
            link(t->mBuilder,0);
            point(t->mSite,1);
            point(t->mFacing,2);
            point(t->mPrevious,3);
            slot(t->mBuilding,d.Id(0));
            slot(t->mAttempts,int(d.i%13)-5);
        } else if (auto* t=dynamic_cast<PlatoonLandScoutTask*>(&task)) {
            link(t->mTarget,1);
            point(t->mDestination,2);
            slot(t->mSearchRadius,d.Scalar());
        } else point(dynamic_cast<PlatoonAirScoutTask&>(task).mDestination,1);
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    return simarmy::Cases<commandplan::Native<commandplan::Scouts>>(argc>1 ? std::atoi(argv[1]):512,"scoutplan64.tmp");
}
