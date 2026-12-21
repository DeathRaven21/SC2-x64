#include "AiBrainLuaInternal.h"
#include "LuaDiagnostic.h"
#include "Platoon.h"

namespace Moho::ai_lua {
namespace {
int DisbandPlatoon(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {              // 0x6451f0
    Army(brain).Disband(*CPlatoon::Require(L,2));
    return 1;
}
int DisbandNamed(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                // 0x6453b0
    if (lua_type(L,2)==LUA_TSTRING) Army(brain).Disband(lua_tostring(L,2));
    return 1;
}

std::string TextAt(lua_State* L,int index,int key) {
    lua_rawgeti(L,index,key);
    auto* text=lua_tostring(L,-1);
    std::string value=text ? text:"";
    lua_pop(L,1);
    return value;
}
void Fill(lua_State* L,int row,SimArmy& army,CPlatoon& pool,CPlatoon& target) {
    lua_rawgeti(L,row,3);
    int limit=LuaArgument(L,-1).ToInteger();
    lua_pop(L,1);
    ESquadClass kind{};
    lua_rawgeti(L,row,4);
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),String(L,-1));
    lua_pop(L,1);
    UnitSet units;
    pool.Select(TextAt(L,row,1).c_str(),limit,units);
    army.RemoveFromPlatoon(units);
    auto* squad=target.GetSquad(kind);
    if (!squad) squad=&target.AddSquad(kind,TextAt(L,row,5).c_str());
    squad->Add(target,units);
}
int MakePlatoon(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {                  // 0x645570
    auto& army=Army(brain);
    CPlatoon* target=nullptr;
    if (lua_istable(L,2)) {
        if (auto* pool=army.FindPlatoon("ArmyPool")) {
            auto count=int(lua_objlen(L,2));
            {
                ScopedWeakPtr<CScriptObject> alive(pool);
                target=army.MakePlatoon(TextAt(L,2,1).c_str(),TextAt(L,2,2).c_str());
                if (!alive.Get()) pool=nullptr;
            }
            if (target && pool) {
                for (int i=1;i<=count;++i) {
                    lua_rawgeti(L,2,i);
                    if (lua_istable(L,-1)) Fill(L,lua_gettop(L),army,*pool,*target);
                    lua_pop(L,1);
                }
            }
        }
    } else if (lua_type(L,2)==LUA_TSTRING && lua_type(L,3)==LUA_TSTRING) {
        target=army.MakePlatoon(lua_tostring(L,2),lua_tostring(L,3));
    }
    Push(L,target);
    return 1;
}
} // namespace

const LuaBinding platoonLifecycle[]{
    {"DisbandPlatoon","CAiBrain:DisbandPlatoon()",Method<DisbandPlatoon>},
    {"DisbandPlatoonUniquelyNamed","CAiBrain:DisbandPlatoonUniquelyNamed()",Method<DisbandNamed>},
    {"MakePlatoon","CAiBrain:MakePlatoon()",Method<MakePlatoon>}
};
} // namespace Moho::ai_lua
