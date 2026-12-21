#include "childplan_native.h"
#include "../src/moho/PlatoonCapture.h"
#include "../src/moho/PlatoonEngineerExpansion.h"
#include "../src/moho/PlatoonEngineerReclaim.h"
#include "../src/moho/PlatoonEngineerSupport.h"

namespace commandplan {
struct Engineers {
    static constexpr size_t Count=6;
    static std::array<RType*,Count> Describe() {
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonEngineerAssistTask>(),
            bptest::Describe<PlatoonEngineerCaptureTask>(),
            bptest::Describe<PlatoonEngineerExpansionBaseTask>(),
            bptest::Describe<PlatoonEngineerPatrolTask>(),
            bptest::Describe<PlatoonEngineerReclaimTask>(),
            bptest::Describe<PlatoonEngineerRepairUnfinishedTask>()
        };
        for (auto* type:types) Require(!type->mSerLoadConstruct);
        // The expansion task has a parent-taking constructor as well as
        // the blank constructor used by reflection.
        RootPlatoonTask parent;
        PlatoonEngineerExpansionBaseTask child(parent);
        Require(child.mParentResult==&parent.mResult && !child.mThread);
        return types;
    }

    template<class Link>
    static void Fields(PlatoonTask& base,Case d,Slot slot,Link link) {
        auto position=[&](Vector3& v) {
            slot(v.x,d.Scalar()+3.f);
            slot(v.y,-d.Scalar());
            slot(v.z,d.Scalar()*.5f);
        };
        switch (d.Kind()) {
        case 0:
            link(dynamic_cast<PlatoonEngineerAssistTask&>(base).mBuilder,0);
            break;
        case 1: {
            auto& t=dynamic_cast<PlatoonEngineerCaptureTask&>(base);
            link(t.mBuilder,0);
            link(t.mTarget,1);
            break;
        }
        case 2:
            Require(dynamic_cast<PlatoonEngineerExpansionBaseTask*>(&base));
            break;
        case 3: {
            auto& t=dynamic_cast<PlatoonEngineerPatrolTask&>(base);
            link(t.mBuilder,0);
            position(t.mPosition);
            slot(t.mStationary,slot.check?0:int(d.i)+1);
            break;
        }
        case 4: {
            auto& t=dynamic_cast<PlatoonEngineerReclaimTask&>(base);
            link(t.mBuilder,0);
            position(t.mPosition);
            if (slot.check) Require(!t.mTarget.Get());
            else t.mTarget.Set(t.mBuilder.Get());
            break;
        }
        case 5:
            link(dynamic_cast<PlatoonEngineerRepairUnfinishedTask&>(base).mBuilder,0);
            break;
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Engineers>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"engineerplan64.tmp");
}
