#include "ResearchPanel.h"
#include "AbilityBlueprint.h"
#include "UserFrame.h"
#include "AniLuaInternal.h"
#include "LuaBindings.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include "UserArmyLua.h"
#include <iterator>

namespace Moho {
namespace {
using ani_lua::Invoke;
UserArmy* Focused(const UserOrderContext& orders) {
    return orders.player?orders.player->Army(orders.view.army):nullptr;
}
UserArmy* Army(lua_State* L) {
    return Focused(*static_cast<UserOrderContext*>(LuaBindingContext(L)));
}
unsigned Find(const UserArmy* army,const char* key) {                          // 0xaa3910
    if (army && key) for (const auto& [id,state]:army->mResearch)
        if (state.name==key) return id;
    // The UI lookup falls back to zero even if zero is a real research ID.
    return 0;
}
const UserResearchState* Get(lua_State* L) {
    auto* army=Army(L);
    return army?army->FindResearch(unsigned(lua_tointeger(L,1))):nullptr;
}
int Name(lua_State* L) {                                                      // 0xab3f80
    lua_pushnumber(L,int(Find(Army(L),lua_tostring(L,1))));
    return 1;
}
int Queued(lua_State* L) {                                                    // 0xab4080
    auto* army=Army(L);
    lua_pushboolean(L,army && int(army->mResearchSpent)>0);
    return 1;
}
int Level(lua_State* L) {                                                     // 0xab4140
    auto* state=Get(L);
    lua_pushnumber(L,state?int(state->count):0);
    return 1;
}
int Spent(lua_State* L) {                                                     // 0xab4210, 0xab42c0
    auto* army=Army(L);
    lua_pushnumber(L,army?int(army->mResearchSpent):0);
    return 1;
}
int Completed(lua_State* L) {                                                 // 0xab4380
    auto* state=Get(L);
    lua_pushboolean(L,state && (state->flags&2));
    return 1;
}
int Total(lua_State* L) {                                                     // 0xab44c0
    auto* state=Get(L);
    lua_pushnumber(L,state?int(state->completed):0);
    return 1;
}
int Started(lua_State* L) {                                                   // 0xab4600
    auto* state=Get(L);
    lua_pushboolean(L,state && (state->flags&9)==9);
    return 1;
}
const ArmyAbilityInfo* FindAbility(const UserArmy& army,const char* slot) {     // 0xaa3a50
    if (slot) for (const auto& item:army.mVariable.mAbilities)
        if (item.mName==slot) return &item;
    return nullptr;
}
int CanUseArmyAbility(lua_State* L) {                                         // 0xab47f0
    const auto& orders=*static_cast<UserOrderContext*>(LuaBindingContext(L));
    auto* army=Focused(orders);
    if (!army) return 0;
    auto* item=FindAbility(*army,lua_tostring(L,1));
    auto* frames=orders.view.frames;
    lua_pushboolean(L,item && item->CanActivate(frames?frames->tick:0));
    return 1;
}
int ArmyAbility(lua_State* L) {                                               // 0xab4960
    auto* army=Army(L);
    if (!army) return 0;
    auto* item=FindAbility(*army,lua_tostring(L,1));
    if (!item || !item->mBlueprint) return 0;
    lua_createtable(L,0,4);
    lua_pushnumber(L,item->mRemainingUses);
    lua_setfield(L,-2,"Uses");
    lua_pushnumber(L,item->mMaxUses);
    lua_setfield(L,-2,"MaxUses");
    lua_pushstring(L,item->mBlueprint->mBlueprintId.c_str());
    lua_setfield(L,-2,"Blueprint");
    lua_pushstring(L,item->mName.c_str());
    lua_setfield(L,-2,"Slot");
    return 1;
}
const LuaBinding queries[]{
    {"GetResearchId","GetResearchId( techID )",Invoke<Name>},
    {"IsResearchInProgress","bool IsResearchInProgress()",Invoke<Queued>},
    {"GetResearchLevel","int GetResearchLevel( techID )",Invoke<Level>},
    {"GetResearchCosts","GetResearchCosts()",Invoke<Spent>},
    {"IsCompletedResearch","IsCompletedResearch( techID )",Invoke<Completed>},
    {"GetCompletedResearchTotal","GetCompletedResearchTotal( techID )",Invoke<Total>},
    {"IsStartedResearch","IsStartedResearch( techToCheck )",Invoke<Started>},
    {"CanUseArmyAbilityInSlot","Check if an army ability may be used",Invoke<CanUseArmyAbility>},
    {"GetArmyAbilityInfoForSlot","Build a table with ability info for the ability in slot",Invoke<ArmyAbility>}
};
} // namespace

ResearchPanel::ResearchPanel(lua_State* L,UserOrderContext& orders):mState(L),mOrders(orders) {
    RegisterUserArmyLua(L,orders);
    RegisterLuaBindings(L,queries,unsigned(std::size(queries)),&orders);
}
UserArmy* ResearchPanel::Focus() const { return Focused(mOrders); }
unsigned ResearchPanel::Id(const std::string& key) const { return Find(Focus(),key.c_str()); }
} // namespace Moho
