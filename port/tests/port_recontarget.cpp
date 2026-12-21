#include "recon_target_host.h"

namespace reconTarget {
struct Driver : Native {
    using Native::Native;
    void FromSquad(U kind,U metric,U side,bool attack,Point point) {
        actor.mVariable.mTransform28.position=cmdr::Vec(point);
        auto* unit=SelectReconTarget(platoon,ESquadClass(kind),category,
            PlatoonTargetMetric(metric),EAlliance(side),attack);
        Value(unit?unit->mConstant.mEntity.value:0);
    }
    void Select(U kind,U metric,U side,bool attack,Point p,float range) {
        auto* unit=SelectReconTarget(platoon,ESquadClass(kind),category,
            PlatoonTargetMetric(metric),EAlliance(side),attack,cmdr::Vec(p),range);
        Value(unit?unit->mConstant.mEntity.value:0);
    }
};
} // namespace reconTarget
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return reconTarget::Cases<reconTarget::Driver>(argc>1?std::atoi(argv[1]):512);
}
