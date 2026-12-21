#include "ResearchPanel.h"
#include "AniLuaInternal.h"
#include "LuaBindings.h"
#include "UserOrder.h"
#include "UserResearch.h"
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
const LuaBinding queries[]{
    {"GetResearchId","GetResearchId( techID )",Invoke<Name>},
    {"IsResearchInProgress","bool IsResearchInProgress()",Invoke<Queued>},
    {"GetResearchLevel","int GetResearchLevel( techID )",Invoke<Level>},
    {"GetResearchCosts","GetResearchCosts()",Invoke<Spent>},
    {"IsCompletedResearch","IsCompletedResearch( techID )",Invoke<Completed>},
    {"GetCompletedResearchTotal","GetCompletedResearchTotal( techID )",Invoke<Total>},
    {"IsStartedResearch","IsStartedResearch( techToCheck )",Invoke<Started>}
};
} // namespace

ResearchPanel::ResearchPanel(lua_State* L,UserOrderContext& orders):mState(L),mOrders(orders) {
    RegisterLuaBindings(L,queries,unsigned(std::size(queries)),&orders);
}
UserArmy* ResearchPanel::Focus() const { return Focused(mOrders); }
unsigned ResearchPanel::Id(const std::string& key) const { return Find(Focus(),key.c_str()); }
} // namespace Moho
