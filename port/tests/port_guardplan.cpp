#include "childplan_native.h"
#include "../src/moho/PlatoonGuard.h"
#include "../src/moho/AiSkirmishBase.h"

namespace commandplan {
struct Guards {
    static constexpr size_t Count=4;
    inline static std::unique_ptr<AiSkirmishBase> base;
    static std::array<RType*,Count> Describe() {
        base=std::make_unique<AiSkirmishBase>();
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonAirGuardBaseTask>(),
            bptest::Describe<PlatoonLandGuardBaseTask>(),
            bptest::Describe<PlatoonNavalGuardBaseTask>(),
            bptest::Describe<PlatoonExpansionGuardTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        return types;
    }
    template<class A> static void Bind(A& a) { rootplan::Context::Bind(a,base.get()); }
    static void Finish() { base.reset(); }
    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        int ticks=int(d.i*17+1);
        if (d.Kind()!=3) {
            auto& t=dynamic_cast<PlatoonBaseGuardTask&>(child);
            link(t.mTarget,0);
            if (d.Kind()!=0 || !slot.check || d.Version(2)>1) slot(t.mTicks,ticks);
        } else {
            auto& t=dynamic_cast<PlatoonExpansionGuardTask&>(child);
            link(t.mTarget,0);
            slot(t.mTicks,ticks);
            slot(t.mExpansion,d.Flag(5)?base.get():nullptr);
            if (!slot.check || d.Version(1)) {
                slot(t.mRange,d.Scalar());
                slot(t.mBacking,d.Flag(6));
            }
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Guards,commandplan::Guards>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"guardplan64.tmp");
}