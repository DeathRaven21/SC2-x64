#include "PlatoonPriorityLua.h"
#include "AiBrainLuaInternal.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "Platoon.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

ESquadClass ReadSquad(lua_State* L) {
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),ai_lua::String(L,2));
    return kind;
}

int SetPrioritizedTargetList(lua_State* L) {                                  // 0x84fbc0
    auto* group=CPlatoon::Require(L,1);
    auto kind=ReadSquad(L);
    if (lua_istable(L,3)) {
        std::vector<EntityCategory> priorities;
        for (int i=1;i<=int(lua_objlen(L,3));++i) {
            lua_rawgeti(L,3,i);
            priorities.push_back(AsEntityCategory(LuaObject(L,-1)));
            lua_pop(L,1);
        }
        if (auto* squad=group->GetSquad(kind)) squad->mTargetPriorities=priorities;
    }
    return 0;
}

int FindPrioritizedUnit(lua_State* L) {                                       // 0x84fe50
    auto* group=CPlatoon::Require(L,1);
    auto kind=ReadSquad(L);
    EAlliance side{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&side),ai_lua::String(L,3));
    bool attack=LuaArgument(L,4).ToBoolean();
    auto point=SCR_ReadVector3(LuaObject(L,5));
    auto radius=LuaArgument(L,6).ToNumber();
    ai_lua::Push(L,group->FindTarget(kind,side,attack,point,radius));
    return 1;
}

const LuaBinding methods[]={
    {"SetPrioritizedTargetList","CPlatoon:SetPrioritizedTargetList()",Invoke<SetPrioritizedTargetList>},
    {"FindPrioritizedUnit","CPlatoon:FindPrioritizedUnit()",Invoke<FindPrioritizedUnit>},
};
} // namespace

PlatoonPriorityLuaBindings::PlatoonPriorityLuaBindings(LuaInitGroups& groups) {
    AI_LUA_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
