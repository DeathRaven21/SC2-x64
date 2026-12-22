#include "WorldViewPad.h"
#include "LuaCallObserver.h"
#include "LuaObject.h"
#include "LuaUtility.h"

namespace Moho {
namespace {
constexpr char slider[]="/lua/ui/game/zoomslider.lua";
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
} // namespace

void WorldViewPad::Slider(lua_State* L,float steps) const {
    if (!L) return;
    RestoreTop stack{L};
    const char* method=steps>0?"ZoomIn":"ZoomOut";
    try {
        auto callback=LuaImportedField(L,slider,method);
        if (!callback.Push()) return;
        lua_pushnumber(L,std::abs(steps));
        lua_pushboolean(L,true);
        lua_pushnumber(L,float(std::abs(int(stick.zoom)))*(1.f/32767.f));
        LuaCallback(L,3,0,method);
    } catch (const LuaRuntimeError&) {
        // Both directions resume at the world-camera check.
    }
}

void WorldViewPad::DeadZone(lua_State* L) const {
    if (!L) return;
    RestoreTop stack{L};
    auto callback=LuaImportedField(L,slider,"JoyStickDead");
    if (!callback.Push()) throw LuaRuntimeError("missing JoyStickDead");
    lua_pushboolean(L,!stick.zoom);
    if (LuaCallback(L,1,0,"JoyStickDead")) {
        auto* error=lua_tostring(L,-1);
        throw LuaRuntimeError(error?error:"JoyStickDead failed");
    }
}
} // namespace Moho
