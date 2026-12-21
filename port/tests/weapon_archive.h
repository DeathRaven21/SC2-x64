#pragma once
#include "../src/moho/WeaponArchive.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"
#include "blueprint_types.h"

namespace weapon64 {
using namespace Moho;
using namespace gpg;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct World {
    Unit unit;
    Entity victim;
    Spec spec;
    RWeaponBlueprint bp{"gun",&spec};
    Sim sim;
    RProjectileBlueprint shell{"shell",&spec};
    template<class A> void Bind(A& a) {
        for (auto ref:{REF_Make(&unit),REF_Make(&victim),REF_Make(&sim),REF_Make(&bp),REF_Make(&shell)}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        }
    }
};
inline UnitWeapon* NewWeapon() {
    auto* type=RTYPE_Of<UnitWeapon>();
    SerConstructResult result;
    type->mSerLoadConstruct(nullptr,0,nullptr,&result);
    bptest::Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
    return static_cast<UnitWeapon*>(result.mObj);
}
} // namespace weapon64
