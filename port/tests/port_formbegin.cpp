#include "../src/moho/UserWorldView.h"
#include "formbegin_fixture.h"

namespace formbegin {
using namespace Moho;
struct Native {
    UserUnit units[4];
    UserSelection selected;
    WorldOrderServices services;
    void Load(const Plan& p) {
        auto& s=services;
        for (U j=0;j<4;++j) {
            auto& u=units[j];
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(p.Movement(j));
            if (p.Has(j)) selected.try_emplace(&u,&u);
            s.formationUnits.try_emplace(&u,&u);
            if (p.Expire(j)) WEAK_InvalidateAll(u.UserEntity::mWeakHead);
        }
        s.anchorMode=1;
        s.anchor={1,2,3};
        s.extent={4,5,6};
        s.direction={7,8,9};
        s.formationId=p.Index();
        s.formationValue3C=24;
        s.formationCount=int(p.Count());
        s.orientation={10,11,12,13};
        s.scale=14;
        s.spacing=15;
        s.distance=16;
    }
    void Trace() {
        auto& s=services;
        std::printf(" %u/%u/%d/%d",U(selected.size()),U(s.formationUnits.size()),int(s.dragging),s.anchorMode);
        for (auto point:{s.anchor,s.extent,s.direction})
            std::printf(" %x %x %x",Bits(point.x),Bits(point.y),Bits(point.z));
        std::printf(" %x %x %x",U(s.formationId),U(s.formationValue3C),U(s.formationCount));
        U values[4];
        std::memcpy(values,&s.orientation,sizeof(values));
        for (U v:values) std::printf(" %x",v);
        std::printf(" %x %x %x",Bits(s.scale),Bits(s.spacing),Bits(s.distance));
    }
    void Start(bool value) { services.SetFormationDragging(selected,value); }
    void Classify() { std::printf(" C%u",U(services.FormationComposition(selected))); }
    void Cycle() { services.CycleFormation(); }
    void Clear() { services.formationUnits.clear(); }
};
} // namespace formbegin
int main(int argc,char** argv) {
    return formbegin::Run<formbegin::Native>(argc>1?std::atoi(argv[1]):512);
}
