#include "childplan_native.h"
#include "../src/moho/PlatoonCommander.h"

namespace commandplan {
struct Commander {
    static constexpr size_t Count=3;
    static std::array<RType*,Count> Describe() {
        return {bptest::Describe<PlatoonCommanderTask>(),bptest::Describe<PlatoonCommanderHeadTask>(),
                bptest::Describe<PlatoonWaitTask>()};
    }
    template<class Slot,class Link>
    static void Fields(PlatoonTask& task,Case d,Slot slot,Link link) {
        if (auto* t=dynamic_cast<PlatoonCommanderTask*>(&task)) {
            link(t->mCommander,0);
            link(t->mTarget,1);
            slot(t->mRadius,d.Scalar());
            slot(t->mReturning,d.Flag(0));
            slot(t->mHunker,d.Flag(1));
            slot(t->mOvercharge,d.Flag(2));
            slot(t->mEscapePod,d.Flag(3));
            slot(t->mRogueNanites,d.Flag(4));
            slot(t->mHunkerId,d.Id(0));
            slot(t->mOverchargeId,d.Id(1));
            slot(t->mEscapePodId,d.Id(2));
            slot(t->mNanitesId,d.Id(3));
        } else if (auto* t=dynamic_cast<PlatoonCommanderHeadTask*>(&task)) {
            link(t->mCommander,0);
            slot(t->mReturning,d.Flag(0));
        } else slot(dynamic_cast<PlatoonWaitTask&>(task).mSeconds,d.Scalar());
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    return simarmy::Cases<commandplan::Native<commandplan::Commander>>(argc>1 ? std::atoi(argv[1]):512,"commandplan64.tmp");
}
