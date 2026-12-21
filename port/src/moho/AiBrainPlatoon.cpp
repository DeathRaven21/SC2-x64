#include "AiBrainLuaInternal.h"
#include "EntityScript.h"
#include "LuaDiagnostic.h"
#include "LuaTableInsert.h"
#include "Platoon.h"
#include "Unit.h"
#include <cstring>

namespace Moho {
CPlatoon* CPlatoon::FromRef(gpg::RRef ref) {
    return static_cast<CPlatoon*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<CPlatoon>()).mObj);
}

CPlatoon* CPlatoon::Require(lua_State* L,int index,bool allowDestroyed) {
    bool found=false;
    auto* object=CScriptObject::Find(L,index,&found);
    if (!found) throw LuaRuntimeError("Expected a game object. (Did you call with '.' instead of ':'?)");
    if (!object) {
        if (allowDestroyed) return nullptr;
        throw LuaRuntimeError("Game object has been destroyed");
    }
    auto* platoon=FromRef(gpg::REF_MakeDynamic(object));
    if (!platoon) throw LuaRuntimeError("Incorrect type of game object.  (Did you call with '.' instead of ':'?)");
    return platoon;
}

namespace ai_lua {
namespace {
template<bool ai> int Count(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {    // 0x6449f0, 0x644bd0
    int total=0;
    if (lua_type(L,2)==LUA_TSTRING) {
        auto* name=lua_tostring(L,2);
        total=ai ? Army(brain).CountPlatoonsWithAI(name)
                 : Army(brain).CountPlatoonsWithTemplate(name);
    }
    lua_pushnumber(L,float(total));
    return 1;
}
int Exists(lua_State* L,CAiBrain&,AiBrainLuaHost&) {                          // 0x644dc0
    lua_pushboolean(L,CPlatoon::Require(L,2,true)!=nullptr);
    return 1;
}
int List(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                       // 0x644f80
    // A replacement table.insert can disband a later member of this snapshot.
    std::vector<ScopedWeakPtr<CScriptObject>> platoons;
    for (auto* p:Army(brain).GetPlatoons()) platoons.emplace_back(p);
    lua_newtable(L);
    for (auto& slot:platoons) {
        auto* p=static_cast<CPlatoon*>(slot.Get());
        if (!p || !_stricmp(p->mUniqueName.c_str(),"ArmyPool")) continue;
        int size=0;
        for (auto* squad:p->mSquads) size+=squad->Size();
        if (size>0) LuaTableInsert(L,p->Table());
    }
    return 1;
}

void ReadUnits(lua_State* L,int index,UnitSet& units) {                         // 0x64c460
    for (int i=1;i<=int(lua_objlen(L,index));++i) {
        lua_rawgeti(L,index,i);
        auto* unit=Unit::Require(L,-1);
        lua_pop(L,1);
        if (unit) units.Insert(unit);
    }
}
int Assign(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                    // 0x645bf0
    if (lua_gettop(L)<5) throw LuaRuntimeError("AssignUnitsToPlatoon expects a formation or nil");
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),String(L,4));
    if (lua_istable(L,3)) {
        auto* target=lua_type(L,2)==LUA_TSTRING
            ? Army(brain).FindPlatoon(lua_tostring(L,2)):CPlatoon::Require(L,2);
        if (target) {
            UnitSet units;
            ReadUnits(L,3,units);
            Army(brain).RemoveFromPlatoon(units);
            auto* squad=target->GetSquad(kind);
            if (!squad) {
                // LuaPlus converts a temporary copy and leaves argument 5 intact.
                lua_pushvalue(L,5);
                squad=&target->AddSquad(kind,lua_tostring(L,-1));
                lua_pop(L,1);
            }
            squad->Add(*target,units);
            CallEntityMethod(*target,"OnUnitsAddedToPlatoon");
        }
    }
    // The original returns one with the incoming values still on the stack.
    return 1;
}
int Find(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                       // 0x645fb0
    Push(L,lua_type(L,2)==LUA_TSTRING ? Army(brain).FindPlatoon(lua_tostring(L,2)):nullptr);
    return 1;
}
} // namespace

const LuaBinding platoonQueries[]{
    {"GetNumPlatoonsWithAI","GetNumPlatoonsWithAI",Method<Count<true>>},
    {"GetNumPlatoonsTemplateNamed","GetNumPlatoonsTemplateNamed",Method<Count<false>>},
    {"PlatoonExists","CAiBrain:PlatoonExists()",Method<Exists>},
    {"GetPlatoonsList","CAiBrain:GetPlatoonsList()",Method<List>}
};
const LuaBinding platoonUnits[]{
    {"AssignUnitsToPlatoon","CAiBrain:AssignUnitsToPlatoon()",Method<Assign>},
    {"GetPlatoonUniquelyNamed","CAiBrain:GetPlatoonUniquelyNamed()",Method<Find>}
};
} // namespace ai_lua
} // namespace Moho
