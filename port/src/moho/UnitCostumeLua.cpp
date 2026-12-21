#include "UnitCostumeLua.h"
#include "AniLuaInternal.h"
#include "CommandCostume.h"
#include "EntityClass.h"
#include "GameRules.h"
#include "LuaDiagnostic.h"
#include "ResourceId.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitAnimation.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

template<bool add>
int Change(lua_State* L) {                                                  // 0x7d7820, 0x7d7a10
    auto& unit=*Unit::Require(L,1);
    auto* costumes=unit.mCostumes;
    if (!costumes) return 0;
    auto* name=LuaArgument(L,2).ToString();
    auto* rules=unit.mSim ? unit.mSim->mRules:nullptr;
    auto* set=rules && name ? rules->FindCostumeSet(RResId(name)):nullptr;
    // The original parses the layer only after a successful lookup.
    if (!set) return 0;
    EUnitCostumeLayer layer{};
    auto* token=LuaArgument(L,3).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&layer),token ? token:"");
    if constexpr (add) costumes->Add(*set,layer);
    else costumes->Remove(*set,layer);
    return 0;
}

int ApplyCostume(lua_State* L) {                                            // 0x7d7c00
    auto& unit=*Unit::Require(L,1);
    RefreshUnitCostume(unit,static_cast<ResourceFactoryHost*>(LuaBindingContext(L)));
    return 0;
}

const LuaBinding methods[]={
    {"AddCostumeSet","AddCostumeSet(costumeSet,layer) - Add a costume set to the given unit",Invoke<Change<true>>},
    {"RemoveCostumeSet","AddCostumeSet(costumeSet,layer) - Remove a costume set to the given unit",Invoke<Change<false>>},
    {"ApplyCostume","AddCostumeSet() - Add a costume set to the given unit",Invoke<ApplyCostume>},
};
} // namespace

UnitCostumeBindings::UnitCostumeBindings(LuaInitGroups& groups,ResourceFactoryHost* resources) {
    Unit::RegisterReflection();
    COMMAND_RegisterCostumeTask();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods(),resources));
}
} // namespace Moho
