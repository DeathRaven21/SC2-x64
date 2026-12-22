#include "WldSessionLua.h"
#include "GameSessionManager.h"
#include "LuaTransfer.h"
#include "SessionLaunch.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using View=WldSessionLua::View;
WldSessionLua& Host(lua_State* L) { return *static_cast<WldSessionLua*>(LuaBindingContext(L)); }
UserWorldInput* Input(const View& v) {
    return v.present && v.orders ? v.orders->view.world:nullptr;
}
UserFrameReceiver* Frames(const View& v) {
    return v.present && v.orders ? v.orders->view.frames:nullptr;
}
int Boolean(lua_State* L,bool value) { lua_pushboolean(L,value); return 1; }

int TogglePause(lua_State* L) {                                              // 0xa8e060 / 0xa8e0d0
    auto& host=Host(L);
    auto v=host.Current();
    if (!v.present || host.PauseBlocked() || v.restrictSpeed) return 0;
    if (auto* input=Input(v)) {
        if (input->pad.BlocksCancel()) input->Resume();
        else input->Pause();
    }
    return 0;
}
int RequestPause(lua_State* L) {                                             // 0xa8e140
    auto v=Host(L).Current();
    if (auto* input=Input(v); input && !v.restrictSpeed) input->Pause();
    return 0;
}
int Resume(lua_State* L) {                                                   // 0xa8e1e0 / 0xa8e250
    auto& host=Host(L);
    auto v=host.Current();
    if (!v.present) return 0;
    if (lua_gettop(L) && LuaArgument(L,1).ToBoolean()) host.ClearMenus();
    if (auto* input=Input(v); input && !v.restrictSpeed) input->Resume();
    return 0;
}
int IsPaused(lua_State* L) {                                                 // 0xa8e2c0 / 0xa8e330
    auto v=Host(L).Current();
    if (!v.present) return 0;
    auto* input=Input(v);
    return Boolean(L,input && input->pad.BlocksCancel());
}
int GameOver(lua_State* L) {                                                 // 0xa8e390
    auto v=Host(L).Current();
    if (!v.present) return 0;
    auto* frames=Frames(v);
    return Boolean(L,frames && frames->stopped);
}
int SourceNames(lua_State* L) {                                              // 0xa8e470 / 0xa8e4e0
    auto v=Host(L).Current();
    if (!v.present) return 0;
    lua_newtable(L);
    int index=1;
    if (v.start) for (const auto& source:v.start->sources) {
        lua_pushstring(L,source.mName.c_str());
        lua_rawseti(L,-2,index++);
    }
    return 1;
}
int LocalSource(lua_State* L) {                                              // 0xa8e620
    auto v=Host(L).Current();
    unsigned index=v.present && v.start ? v.start->localIndex:255;
    lua_pushnumber(L,index==255 ? 0.f:float(int(index+1)));
    return 1;
}
int Replay(lua_State* L) {                                                   // 0xa8e720
    auto v=Host(L).Current();
    return Boolean(L,v.present && v.replay);
}
int Recording(lua_State* L) {                                                // 0xa8e820
    auto v=Host(L).Current();
    return Boolean(L,v.present && v.start && v.start->createReplay);
}
int Multiplayer(lua_State* L) {                                              // 0xa8e920
    auto v=Host(L).Current();
    return Boolean(L,v.present && v.restrictSpeed);
}
int Observers(lua_State* L) {                                                // 0xa8eb00
    auto v=Host(L).Current();
    return Boolean(L,v.present && v.allowObservers);
}
int CanRestart(lua_State* L) {                                               // 0xa8ec00 / 0xa8ec70
    auto& host=Host(L);
    auto v=host.Current();
    return Boolean(L,v.present && (v.start ? bool(v.start->info):host.phase.canRestart));
}
int Scenario(lua_State* L) {                                                 // 0xa8ed80 / 0xa8edf0
    auto v=Host(L).Current();
    if (!v.present) return 0;
    // Same-root callers receive the actual reference, including mutations.
    // A separate menu VM cannot borrow a Lua object from the game VM.
    if (v.scenario && v.scenario->PushArgument(L).IsPresent()) return 1;
    if (v.scenario && LuaCopyObject(*v.scenario,L).PushArgument(L).IsPresent()) return 1;
    lua_pushnil(L);
    return 1;
}
int EndGame(lua_State* L) {                                                  // 0xa8ee80
    auto& host=Host(L);
    auto v=host.Current();
    if (!v.present) return 0;
    if (v.orders) v.orders->driver.EjectOthers();
    v=host.Current();
    if (v.present && v.start && v.start->manager) v.start->manager->Disconnect();
    return 0;
}
int Deactivate(lua_State* L) {                                               // 0xa8f020
    auto* frames=Frames(Host(L).Current());
    if (frames && frames->services) frames->services->uiHidden=LuaArgument(L,1).ToBoolean();
    return 0;
}
} // namespace

const LuaBinding WldSessionLua::status[15]={
    {"SessionTogglePause","Toggles the pause state of the world simulation.",TogglePause},
    {"SessionRequestPause","Pause the world simulation.",RequestPause},
    {"SessionResume","Resume the world simulation.  SessionResume( clearMenus = false )",Resume},
    {"SessionIsPaused","Return true if the session is paused.",IsPaused},
    {"SessionIsGameOver","Return true if the session has been won or lost yet.",GameOver},
    {"SessionGetCommandSourceNames","Return a table of  command sources.",SourceNames},
    {"SessionGetLocalCommandSource","Return the local command source.  Returns 0 if the local client can't issue commands.",LocalSource},
    {"SessionIsReplay","Return true if the active session is a replay session.",Replay},
    {"SessionIsBeingRecorded","Return true if the active session is a being recorded.",Recording},
    {"SessionIsMultiplayer","Return true if the active session is a multiplayer session.",Multiplayer},
    {"SessionIsObservingAllowed","Return true if observing is allowed in the active session.",Observers},
    {"SessionCanRestart","Return true if the active session can be restarted.",CanRestart},
    {"SessionGetScenarioInfo","Return the table of scenario info that was originally passed to the sim on launch.",Scenario},
    {"SessionEndGame","End the current game session.  The session says active, we just disconnect from everyone else and freeze play.",EndGame},
    {"DeactivateUI","Hide all UI",Deactivate}
};
} // namespace Moho
