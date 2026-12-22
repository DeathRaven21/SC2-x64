#include "childplan_native.h"
#include "../src/moho/PlatoonNUC.h"
#include "../src/moho/PlatoonSilo.h"
#include "../src/moho/UnitWeapon.h"

namespace commandplan {
struct Silos {
    inline static std::unique_ptr<UnitWeapon> weapon;
    static constexpr size_t Count=3;
    static std::array<RType*,Count> Describe() {
        weapon=std::make_unique<UnitWeapon>();
        std::array<RType*,Count> types{
            bptest::Describe<PlatoonNUCTask>(),
            bptest::Describe<PlatoonNukeTask>(),
            bptest::Describe<PlatoonShieldMelterTask>()
        };
        for (auto* t:types) Require(!t->mSerLoadConstruct);
        Require(types[0]->mVersion==1 && types[1]->mVersion==2 && !types[2]->mVersion);
        return types;
    }
    template<class A> static void Bind(A& a) { rootplan::Context::Bind(a,weapon.get()); }
    static void Finish() { weapon.reset(); }
    template<class Link>
    static void Fields(PlatoonTask& child,Case d,Slot slot,Link link) {
        if (d.Kind()==0) {
            auto& t=dynamic_cast<PlatoonNUCTask&>(child);
            slot(t.mRange,d.Scalar());
            link(t.mCannon,0);
            auto* unit=t.mCannon.Get();
            bool cargo=unit && d.Flag(5);
            if (!slot.check) {
                if (cargo) t.mCargo.Insert(unit);
            } else if (cargo && d.Version(1)) {
                Require(t.mCargo.mMembers.size()==1 && t.mCargo.mMembers[0]==unit);
            } else Require(t.mCargo.mMembers.empty());
        } else if (d.Kind()==1) {
            auto& t=dynamic_cast<PlatoonNukeTask&>(child);
            slot(t.mRange,d.Scalar());
            if (!slot.check || d.Version(2)>1) slot(t.mMissileMass,d.Scalar()+33.75f);
            else Require(t.mMissileMass==-1.f);
            slot(t.mArmed,int(d.i%8));
            slot(t.mLaunchers,int(d.i%37+8));
        } else {
            auto& t=dynamic_cast<PlatoonShieldMelterTask&>(child);
            slot(t.mRange,d.Scalar());
            slot(t.mRadius,d.Scalar()+17.f);
            link(t.mLauncher,0);
            auto* w=d.Flag(6)?weapon.get():nullptr;
            if (slot.check) Require(t.mWeapon.Get()==w);
            else t.mWeapon.Set(w);
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Silos,commandplan::Silos>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1152,"siloplan64.tmp");
}
