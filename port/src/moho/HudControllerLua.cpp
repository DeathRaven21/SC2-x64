#include "HudControllerLua.h"
#include "HudCommandPanel.h"
#include "HudController.h"
#include "LuaBindings.h"
#include "AniLuaInternal.h"
#include "UISceneConsole.h"
#include "UserSelectionInsert.h"
#include "UserUnit.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
void HudControllerLuaHost::SelectionChanged(const UserSelection& units) const {
    if (active && !active()) return;
    if (selection) selection(units);
    if (construction) construction(units);
    if (commands && view) commands->Selection(*view,units);
    if (highlights) highlights(units);
}

namespace {
HudControllerLuaHost* Context(lua_State* L) {
    return static_cast<HudControllerLuaHost*>(LuaBindingContext(L));
}
HudController* Current(lua_State* L) {
    auto* host=Context(L);
    return host?host->hud:nullptr;
}

// These handlers return one without pushing. Preserve the last argument
// when supplied, and give an empty call a valid result slot.
int Last(lua_State* L) {
    if (!lua_gettop(L)) lua_pushnil(L);
    return 1;
}

template<void(HudController::*Method)()> int Update(lua_State* L) {
    if (auto* hud=Current(L)) (hud->*Method)();
    return Last(L);
}

int Selection(lua_State* L) {                                                 // 0xbe14d0
    UserSelection units;
    unsigned count=lua_istable(L,1)?LuaLength(L,1):0;
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,1,int(i));
        auto* unit=RequireScriptObject<UserUnit>(L,-1);
        lua_pop(L,1);
        if (unit) InsertUserSelection(units,unit,unit);
    }
    if (auto* host=Context(L)) host->SelectionChanged(units);
    return Last(L);
}

int NIS(lua_State* L) {                                                       // 0xbe16e0
    if (auto* hud=Current(L)) hud->SetNISActive(lua_toboolean(L,1)!=0);
    return Last(L);
}

int Lock(lua_State* L) {                                                      // 0xbe17b0
    auto* host=Context(L);
    if (host && host->scenes) host->scenes->SetInputDisabled(lua_toboolean(L,1)!=0);
    return 0;
}

int Loading(lua_State* L) {                                                   // 0xbe1910
    auto* hud=Current(L);
    lua_pushboolean(L,hud && hud->loadingSave);
    return 1;
}

int Tips(lua_State* L) {                                                      // 0xbe19d0
    if (auto* hud=Current(L)) hud->tipsEnabled=lua_toboolean(L,1)!=0;
    return 0;
}

const LuaBinding bindings[]{
    {"UIGameInit","UIGameInit - Initializes the UIGame interface handling.",Update<&HudController::Initialize>},
    {"UIGamePostInit","UIGamePostInit - Initializes the UIGame interface handling.",Update<&HudController::Activate>},
    {"UITempResearchInit","UITempResearchInit - Initializes the new Research UI to work with the old UI.",
     Update<&HudController::InitializeResearch>},
    {"UIGameShutdown","UIGameShutdown - Shuts down the UIGame interface handling.",Update<&HudController::Shutdown>},
    {"UITempResearchShutdown","UITempResearchShutdown - Shuts down the new Research UI (used only by the old UI).",
     Update<&HudController::ShutdownResearch>},
    {"UIGameSelectionChanged","UIGameSelectionChanged( newSelection ) - Called whenever the in-game selection changes.",ani_lua::Invoke<Selection>},
    {"UISetNISActive","UISetNISActive - Sets the NIS interfaces active or inactive.",NIS},
    {"UISetLockInput","UISetLockInput - Sets the input state for the game.",Lock},
    {"UIGameActiveRecall","UIGameActiveRecall - Recalls all ui to activate to the original state.",
     Update<&HudController::RestoreVisibility>},
    {"UIGameIsLoadingSave","UIGameIsLoadingSave - See if we're loading a game from a save.",Loading},
    {"UIShowToolTips","UIShowToolTips - Sets the visibility of in-game tool tips.",Tips}
};
} // namespace

HudControllerBindings::HudControllerBindings(LuaInitGroups& groups,HudControllerLuaHost* host)
    : mInit(groups.user,bindings[0],"<global>",nullptr,host),
      mPost(groups.user,bindings[1],"<global>",nullptr,host),
      mResearch(groups.user,bindings[2],"<global>",nullptr,host),
      mClose(groups.user,bindings[3],"<global>",nullptr,host),
      mCloseResearch(groups.user,bindings[4],"<global>",nullptr,host),
      mSelection(groups.user,bindings[5],"<global>",nullptr,host),
      mNIS(groups.user,bindings[6],"<global>",nullptr,host),
      mLock(groups.user,bindings[7],"<global>",nullptr,host),
      mRecall(groups.user,bindings[8],"<global>",nullptr,host),
      mLoading(groups.user,bindings[9],"<global>",nullptr,host),
      mTips(groups.user,bindings[10],"<global>",nullptr,host) {}
} // namespace Moho::ui
