#include "childplan_native.h"
#include "../src/moho/PlatoonBombardment.h"
#include "../src/moho/PlatoonMoveNear.h"
#include "../src/moho/PlatoonNanite.h"
#include "../src/moho/PlatoonSilo.h"
#include "../src/moho/PlatoonStructure.h"
#include "../src/moho/UnitWeapon.h"

namespace commandplan {
struct Structures {
    inline static std::unique_ptr<UnitWeapon> weapon;
    static constexpr size_t Count=9;
    static std::array<RType*,Count> Describe() {
        weapon=std::make_unique<UnitWeapon>();
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonMoveNearTask>(),
            bptest::Describe<PlatoonArtilleryTask>(),
            bptest::Describe<PlatoonTMLTask>(),
            bptest::Describe<PlatoonAntiNukeTask>(),
            bptest::Describe<PlatoonRogueNaniteTask>(),
            bptest::Describe<PlatoonMagnetTask>(),
            bptest::Describe<PlatoonAegisTask>(),
            bptest::Describe<PlatoonMassFabTask>(),
            bptest::Describe<PlatoonIlluminatorTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        return types;
    }
    template<class A> static void Bind(A& a) { rootplan::Context::Bind(a,weapon.get()); }
    static void Finish() { weapon.reset(); }

    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        auto point=[&](gpg::Vector3& v,float& f) {
            slot(v.x,d.Scalar());
            slot(v.y,-33.5f);
            slot(v.z,d.Scalar()+10.f);
            slot(f,d.Scalar()-9.25f);
        };
        switch (d.Kind()) {
        case 0: {
            auto& t=dynamic_cast<PlatoonMoveNearTask&>(child);
            point(t.mGoal,t.mRadius);
            slot(t.mSquad,ESquadClass(1+(d.i/9)%5));
            break;
        }
        case 1:
        case 2: {
            auto& t=dynamic_cast<PlatoonBombardmentTask&>(child);
            point(t.mPosition,t.mRange);
            break;
        }
        case 3: {
            auto& t=dynamic_cast<PlatoonAntiNukeTask&>(child);
            link(t.mLauncher,0);
            slot(t.mWeapon,d.Flag(6)?weapon.get():nullptr);
            break;
        }
        case 4: {
            auto& t=dynamic_cast<PlatoonRogueNaniteTask&>(child);
            link(t.mTarget,0);
            slot(t.mThreshold,d.Scalar());
            break;
        }
        case 5: link(dynamic_cast<PlatoonMagnetTask&>(child).mUnit,0); break;
        case 6: link(dynamic_cast<PlatoonAegisTask&>(child).mUnit,0); break;
        case 7: link(dynamic_cast<PlatoonMassFabTask&>(child).mUnit,0); break;
        case 8: link(dynamic_cast<PlatoonIlluminatorTask&>(child).mUnit,0); break;
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Structures,commandplan::Structures>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1728,"structureplan64.tmp");
}
