#include "ResearchActions.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
char hidden;
void Lock(lua_State* L,bool value) {
    // The original's single user-side flag is local to the player's VM.
    lua_pushlightuserdata(L,&hidden);
    lua_pushboolean(L,value);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
int LockHidden(lua_State* L) {                                                // 0xc02d20, 0xc02db0
    Lock(L,lua_toboolean(L,1));
    // The callback returns one value without pushing, leaving the argument.
    if (!lua_gettop(L)) lua_pushnil(L);
    return 1;
}
constexpr LuaBinding lockForm{
    "UIResearchLockHidden","UIResearchLock - Locks the Research UI from displaying ( bool ture = locked off).",
    LockHidden
};
} // namespace

ResearchActions::ResearchActions(lua_State* L,ResearchPanel& panel,Console* console)
    : mState(L),mPanel(panel) {
    RegisterLuaBindings(L,&lockForm,1,nullptr);
    if (console) {
        mToggle=std::make_unique<CConFunc>(*console,"ToggleResearchMenu",
            "Toggles the display of the research menu.",
            [this](const ConsoleArgs&){ Toggle(); });
    }
}

bool ResearchActions::Locked() const {
    lua_pushlightuserdata(mState,&hidden);
    lua_rawget(mState,LUA_REGISTRYINDEX);
    bool value=lua_toboolean(mState,-1);
    lua_pop(mState,1);
    return value;
}

void ResearchActions::SetLocked(bool value) { Lock(mState,value); }             // 0xbf81c0

bool ResearchActions::Toggle() {
    if (hudBlocked || !windowReady) return false;
    if (sound) {
        sound(mOpen?"SC2/SC2/Interface/Research/snd_UI_Research_window_close":
                    "SC2/SC2/Interface/Research/snd_UI_Research_window_open");
    }
    if (!mOpen) return Show();
    Close();
    return true;
}

// Objective links use the direct open path (0xbfaeb0), without the
// window toggle sound. The category's own selection event can play a cue.
bool ResearchActions::Show() {
    if (!windowReady || hudBlocked || viewBlocked || Locked()) return false;
    mPanel.Refresh();
    mOpen=true;
    return true;
}

void ResearchActions::Close() { mOpen=false; }

bool ResearchActions::HudOpenResearch(unsigned event) {
    if (event==1) Toggle();
    return true;
}

bool ResearchActions::CloseResearchMenu(unsigned event) {
    if (event!=1) return false;
    Close();
    return true;
}

bool ResearchActions::AttemptResearch(unsigned event,const std::string& tech) {
    if (event!=1) return false;
    mPurchase=mPanel.TryResearch(tech);
    if (sound) {
        auto& sounds=mPanel.Grid().sounds;
        auto it=sounds.find(mPurchase?"buy":"failure");
        if (it!=sounds.end()) sound(it->second);
    }
    return true;
}
} // namespace Moho
