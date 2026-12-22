#include "UIOverlayLua.h"
#include "RangeOverlayLua.h"
#include "UserOrder.h"
#include <cstdlib>
#include <algorithm>
#include <climits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UIOverlayContext* Active(lua_State* L) {
    auto* state=static_cast<UIOverlayContext*>(LuaBindingContext(L));
    return state && state->orders.view.session?state:nullptr;
}

// Both legacy toggles return no results without reading their arguments.
// The retail overlay filters use SetOverlayFilter(s) instead.
int LegacyOverlay(lua_State*) { return 0; }                                    // 0xa469d0, 0xa46a50

int RenderOverlayEconomy(lua_State* L) {                                       // 0xa46ad0, 0xa46b70
    if (auto* state=Active(L)) state->filters.economy=LuaArgument(L,1).ToBoolean();
    return 0;
}
int TeamColorMode(lua_State* L) {                                              // 0xa46ba0, 0xa46c40
    if (auto* state=Active(L)) state->filters.teamColors=LuaArgument(L,1).ToBoolean();
    return 0;
}

int GetUnitById(lua_State* L) {                                                // 0xa46ce0
    auto* state=Active(L);
    if (state) {
        const char* id=LuaArgument(L,1).ToString();
        if (id) {
            // The original CRT uses a signed 32-bit decimal conversion.
            auto parsed=std::strtol(id,nullptr,10);
            auto key=unsigned(std::clamp<long>(parsed,INT_MIN,INT_MAX));
            const auto& entities=state->orders.entities;
            auto it=entities.find(key);
            if (it!=entities.end()) {
                auto* unit=dynamic_cast<UserUnit*>(it->second);
                if (unit && unit->Table().PushArgument(L).IsPresent()) return 1;
            }
        }
    }
    lua_pushnil(L);
    return 1;
}

int IsRetailBuild(lua_State* L) {                                              // 0xa46fc0, 0xa47050
    lua_pushboolean(L,1);
    return 1;
}
const LuaBinding bindings[]={
    {"RenderOverlayMilitary","RenderOverlayMilitary(bool)",LegacyOverlay},
    {"RenderOverlayIntel","RenderOverlayIntel(bool)",LegacyOverlay},
    {"RenderOverlayEconomy","RenderOverlayEconomy(bool)",RenderOverlayEconomy},
    {"TeamColorMode","TeamColorMode(bool)",TeamColorMode},
    {"GetUnitById","GetUnitById(id)",GetUnitById},
    {"IsRetailBuild","is this a retail build",IsRetailBuild}
};
} // namespace

UIOverlayBindings::UIOverlayBindings(LuaInitGroups& groups,UIOverlayContext& context)
    : mMilitary(groups.user,bindings[0],"<global>",nullptr,&context),
      mIntel(groups.user,bindings[1],"<global>",nullptr,&context),
      mEconomy(groups.user,bindings[2],"<global>",nullptr,&context),
      mTeam(groups.user,bindings[3],"<global>",nullptr,&context),
      mLookup(groups.user,bindings[4],"<global>",nullptr,&context),
      mRetail(groups.core,bindings[5]) {}

void RegisterUIOverlayLua(lua_State* L,UIOverlayContext& context) {
    RegisterLuaBindings(L,bindings,6,&context);
}
} // namespace Moho
