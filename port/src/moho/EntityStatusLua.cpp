#include "EntityStatusLua.h"
#include "AniLuaInternal.h"
#include "CommandTaskActions.h"
#include "EntityLua.h"
#include "LuaDiagnostic.h"
#include "STIStates.h"
#include "Unit.h"
#include "UnitComponents.h"
#include <string>

namespace Moho {
namespace {
using ani_lua::Invoke;

int Resurrect(lua_State* L) {                                                // 0x77f4f0
    auto* entity=Entity::Require(L,1);
    auto* source=lua_isnoneornil(L,2) ? nullptr:RequireScriptObject<Entity>(L,2,true);
    auto* reason=LuaArgument(L,3).ToString();
    std::string cause=reason ? reason:"";
    float ratio=LuaArgument(L,4).ToNumber();
    if (auto* unit=entity->AsUnit())
        RequireCommandActions(unit->mSim).Resurrect(*unit,source,cause.c_str(),ratio);
    else ResurrectEntity(*entity,ratio);
    return 0;
}

int SetEntityState(lua_State* L) {                                           // 0x77f790
    auto* entity=Entity::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    EEntityState state{};
    auto ref=gpg::REF_MakeDynamic(&state);                                    // 0x780450
    // The setter silently ignores unknown names. The getter reports them.
    if (ref.mType->SetLexical(ref,name ? name:"")) {
        unsigned bit=1u<<(unsigned(state)&31);
        auto& flags=entity->mVariable.mUnknown18;
        flags=int(LuaArgument(L,3).ToBoolean() ? unsigned(flags)|bit:unsigned(flags)&~bit);
    }
    return 0;
}

int IsEntityState(lua_State* L) {                                            // 0x77f930
    auto* entity=Entity::Require(L,1);
    EEntityState state{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&state),name ? name:"");
    lua_pushboolean(L,entity->HasFlag(unsigned(state)));
    return 1;
}

const LuaBinding methods[]={
    {"Resurrect","Entity:Resurrect(instigator,cause,newHealthRatio)",Invoke<Resurrect>},
    {"SetEntityState","Entity:SetEntityState(name, bool)",Invoke<SetEntityState>},
    {"IsEntityState","Entity:IsEntityState(stateName)",Invoke<IsEntityState>},
};
} // namespace

EntityStatusBindings::EntityStatusBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    STI_RegisterStates();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Entity",&EntityMethods()));
}
} // namespace Moho
