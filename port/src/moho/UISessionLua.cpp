#include "UISessionLua.h"
#include "ClientManager.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include "ScriptColor.h"
#include "SimVectorCount.h"
#include <cstdint>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UserOrderContext& Orders(lua_State* L) { return *static_cast<UserOrderContext*>(LuaBindingContext(L)); }

int GetSimRate(lua_State* L) {                                                 // 0xa42950, 0xa429f0
    lua_pushnumber(L,float(Orders(L).driver.Clients().EffectiveGameSpeed()));
    return 1;
}

void ArmyTable(lua_State* L,const UserArmy& army) {
    const auto& c=army.mConstant;
    const auto& v=army.mVariable;
    lua_createtable(L,0,9);
    lua_pushstring(L,c.mArmyName.c_str());
    lua_setfield(L,-2,"name");
    lua_pushstring(L,c.mPlayerName.c_str());
    lua_setfield(L,-2,"nickname");
    lua_pushnumber(L,float(int(unsigned(v.mFaction)+1)));
    lua_setfield(L,-2,"faction");
    SCR_ColorObject(L,v.mPlayerColor).PushArgument(L);
    lua_setfield(L,-2,"color");
    SCR_ColorObject(L,v.mArmyColor).PushArgument(L);
    lua_setfield(L,-2,"iconColor");
    lua_pushboolean(L,v.mUnknown10F);
    lua_setfield(L,-2,"showScore");
    lua_pushboolean(L,c.mCivilian);
    lua_setfield(L,-2,"civilian");
    lua_pushboolean(L,!_stricmp(v.mPersonality.c_str(),"human"));
    lua_setfield(L,-2,"human");
    lua_pushboolean(L,v.mUnknown160);
    lua_setfield(L,-2,"outOfGame");
    lua_newtable(L);
    int n=0;
    const auto& sources=v.mSetC0;
    for (auto i=sources.GetNext(~0u);i!=sources.Max();i=sources.GetNext(i)) {
        lua_pushnumber(L,float(int(i+1)));
        lua_rawseti(L,-2,++n);
    }
    lua_setfield(L,-2,"authorizedCommandSources");
}

int GetArmiesTable(lua_State* L) {                                             // 0xa42a30, 0xa42aa0
    auto& orders=Orders(L);
    // Snapshot the list of pointers at +0x404 before entering Lua. Empty
    // slots count toward numArmies and retain their index in armiesTable.
    std::vector<UserArmy*> slots;
    if (orders.player) {
        SimVectorCount<4>(orders.player->armies.size());
        slots=orders.player->armies;                                           // 0xa471b0, 0xa4b160
    }
    lua_newtable(L);
    lua_pushnumber(L,float(slots.size()));
    lua_setfield(L,-2,"numArmies");
    auto focus=orders.view.army;
    lua_pushnumber(L,focus==~0u?-1.f:float(int(focus+1)));
    lua_setfield(L,-2,"focusArmy");
    lua_createtable(L,int(slots.size()),0);
    for (unsigned i=0;i<slots.size();++i) {
        if (!slots[i]) continue;
        ArmyTable(L,*slots[i]);
        lua_rawseti(L,-2,int(i+1));
    }
    lua_setfield(L,-2,"armiesTable");
    return 1;
}

int GetArmyScore(lua_State*) {                                                 // 0xa42fd0
    // The shipping binding returns zero results despite the int help text.
    return 0;
}

int DeleteCommand(lua_State* L) {                                              // 0xa43050, 0xa430c0
    auto& orders=Orders(L);
    float value=LuaArgument(L,1).ToNumber();
    // FISTP qword in truncate mode, then retain the low 32 bits of the id.
    unsigned id=value>=-0x1p63f && value<0x1p63f?unsigned(std::int64_t(value)):0u;
    if (auto* cmd=orders.commands.Find(id)) orders.DecreaseCount(*cmd,1);
    return 0;
}

const LuaBinding bindings[]={
    {"GetSimRate","number GetSimRate()",GetSimRate},
    {"GetArmiesTable","armyInfo GetArmiesTable()",GetArmiesTable},
    {"GetArmyScore","int GetArmyScore(armyIndex)",GetArmyScore},
    {"DeleteCommand","DeleteCommand(id)",DeleteCommand}
};
} // namespace

UISessionBindings::UISessionBindings(LuaInitGroups& groups,UserOrderContext& orders)
    : mRate(groups.user,bindings[0],"<global>",nullptr,&orders),
      mArmies(groups.user,bindings[1],"<global>",nullptr,&orders),
      mScore(groups.user,bindings[2],"<global>",nullptr,&orders),
      mDelete(groups.user,bindings[3],"<global>",nullptr,&orders) {}

void RegisterUISessionLua(lua_State* L,UserOrderContext& orders) {
    RegisterLuaBindings(L,bindings,4,&orders);
}
} // namespace Moho