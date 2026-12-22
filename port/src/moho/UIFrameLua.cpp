#include "UIFrameLua.h"
#include "UIConsole.h"
#include "MauiFrame.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UIFrameLua& Host(lua_State* L) { return *static_cast<UIFrameLua*>(LuaBindingContext(L)); }
int ExitApplication(lua_State* L) {                                            // 0xa3e1b0
    auto& host=Host(L);
    if (host.exitApplication) host.exitApplication();
    return 0;
}
int ExitGame(lua_State* L) {                                                   // 0xa3e230
    auto& host=Host(L);
    if (host.exitGame) host.exitGame(7,false);
    return 0;
}
int RestartSession(lua_State* L) {
    Host(L).phase.RequestRestart();
    return 0;
}
int Frame(lua_State* L) { return Host(L).GetFrame(L); }
int Clear(lua_State* L) { return Host(L).ClearFrame(L); }
int Count(lua_State* L) { return Host(L).GetNumRootFrames(L); }

// On failure both retail bindings return one without pushing anything.
// The top value is the last argument, or the calling closure itself.
// Reproduce the latter explicitly to avoid reading below Lua's stack base.
int Unavailable(lua_State* L) {
    if (!lua_gettop(L)) {
        lua_Debug call{};
        if (!lua_getstack(L,0,&call) || !lua_getinfo(L,"f",&call)) return 0;
    }
    return 1;
}
} // namespace

int UIFrameLua::GetFrame(lua_State* L) const {
    if (ready && !ready()) return Unavailable(L);
    auto head=unsigned(LuaArgument(L,1).ToInteger());
    if (head>=ui.frames.size() || !ui.frames[head]) return 0;
    return ui.frames[head]->Table().PushArgument(L).State()?1:0;
}
int UIFrameLua::ClearFrame(lua_State* L) const {
    lua_settop(L,1);
    if ((!ready || ready()) && clearFrame) {
        LuaArgument head(L,1);
        clearFrame(head.IsNil()?-1:head.ToInteger());
    }
    return 0;
}
int UIFrameLua::GetNumRootFrames(lua_State* L) const {
    if (ready && !ready()) return Unavailable(L);
    lua_pushnumber(L,float(ui.frames.size()));
    return 1;
}

const LuaBinding UIFrameLua::bindings[6]={
    {"ExitApplication","ExitApplication - request that the application shut down",ExitApplication},
    {"ExitGame","ExitGame() - Quits the sim, but not the app",ExitGame},
    {"RestartSession","RestartSession() - Restart the current mission/skirmish/etc",RestartSession},
    {"GetFrame","frame GetFrame(int head) - return the root UI frame for a given head",Frame},
    {"ClearFrame","ClearFrame(int head) - destroy all controls in frame, nil head will clear all frames",Clear},
    {"GetNumRootFrames","int GetNumRootFrames() - returns the current number of root frames (typically one per head",Count}
};

UIFrameLuaBindings::UIFrameLuaBindings(LuaInitGroups& groups,UIFrameLua& host)
    : mApplication(groups.user,UIFrameLua::bindings[0],"<global>",nullptr,&host),
      mGame(groups.user,UIFrameLua::bindings[1],"<global>",nullptr,&host),
      mRestart(groups.user,UIFrameLua::bindings[2],"<global>",nullptr,&host),
      mGet(groups.user,UIFrameLua::bindings[3],"<global>",nullptr,&host),
      mClear(groups.user,UIFrameLua::bindings[4],"<global>",nullptr,&host),
      mCount(groups.user,UIFrameLua::bindings[5],"<global>",nullptr,&host) {}

void UIFrameLua::Register(lua_State* L) { RegisterLuaBindings(L,bindings,6,this); }

} // namespace Moho
