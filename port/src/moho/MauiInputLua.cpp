#include "MauiInputLua.h"
#include "MauiInputCapture.h"
#include "MauiInputSettings.h"
#include "MauiControl.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "gpg/Hash.h"
#include <cstdint>
#include <cstring>
extern "C" {
#include <lauxlib.h>
}

namespace Moho {
namespace {
int AnyInputCapture(lua_State* L) {
    lua_pushboolean(L,MAUI_InputCaptures().Any());
    return 1;
}
int GetInputCapture(lua_State* L) {
    auto* current=MAUI_InputCaptures().Current();
    if (!current || !current->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}
int AddInputCapture(lua_State* L) {
    MAUI_InputCaptures().Add(ani_lua::Require<CMauiControl>(L));
    return 0;
}
int RemoveInputCapture(lua_State* L) {
    MAUI_InputCaptures().Remove(ani_lua::Require<CMauiControl>(L));
    return 0;
}
int LogicalXOR(lua_State* L) {
    const auto first=LuaArgument(L,1).ToBoolean();
    const auto second=LuaArgument(L,2).ToBoolean();
    lua_pushboolean(L,first!=second);
    return 1;
}
int IsBuildQueueInAppendMode(lua_State* L) {
    lua_pushboolean(L,MauiInputSettings::autoAppendMode);
    return 1;
}
int EnableMouse(lua_State*) { MauiInputSettings::disableMouseEvents=false;return 0; }
int DisableMouse(lua_State*) { MauiInputSettings::disableMouseEvents=true;return 0; }

int HashString(lua_State* L) {
    const char* text=luaL_checkstring(L,1);
    // 0x9b8610 stops at the first NUL and uses light userdata for the
    // 32-bit tag. The value is opaque and must never be dereferenced.
    const std::uintptr_t value=gpg::HashBytes(text,unsigned(std::strlen(text)));
    lua_pushlightuserdata(L,reinterpret_cast<void*>(value));
    return 1;
}
int GetBuildVersion(lua_State* L) {
    // 0x9b86a0 uses -1 and the zero-initialized string at 0x18c97a8.
    lua_pushfstring(L,"Build: %d %s",-1,"");
    return 1;
}
} // namespace

void MAUI_RegisterInputCoreMethods(lua_State* L) {
    LuaInitGroups groups;
    CScrLuaBinder hash(groups.core,{"HashString","HashString - Get the hash data",HashString});
    CScrLuaBinder version(groups.core,{"GetBuildVersion",
        "GetBuildVersion - Get the build number/date time stamp of game",GetBuildVersion});
    groups.core.Apply(L);
}

void MAUI_RegisterInputMethods(lua_State* L) {
    using ani_lua::Invoke;
    LuaInitGroups groups;
    CScrLuaBinder any(groups.user,{"AnyInputCapture",
        "bool AnyInputCapture() - returns true if there is anything currently on the capture stack",AnyInputCapture});
    CScrLuaBinder get(groups.user,{"GetInputCapture",
        "control GetInputCapture() - returns the current capture control, or nil if none",Invoke<GetInputCapture>});
    CScrLuaBinder add(groups.user,{"AddInputCapture",
        "AddInputCapture(control) - set a control as the current capture",Invoke<AddInputCapture>});
    CScrLuaBinder remove(groups.user,{"RemoveInputCapture",
        "RemoveInputCapture(control) - remove the control from the capture array (always first from back)",
        Invoke<RemoveInputCapture>});
    CScrLuaBinder logical(groups.user,{"LogicalXOR","bool LogicalXOR(bool,bool)",LogicalXOR});
    CScrLuaBinder append(groups.user,{"IsBuildQueueInAppendMode",
        "bool IsBuildQueueInAppendMode()",IsBuildQueueInAppendMode});
    CScrLuaBinder enable(groups.user,{"EnableMouse","EnableMouse()",EnableMouse});
    CScrLuaBinder disable(groups.user,{"DisableMouse","DisableMouse()",DisableMouse});
    groups.user.Apply(L);
}
} // namespace Moho
