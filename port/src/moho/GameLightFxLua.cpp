#include "GameLightFxLua.h"
#include "GameLightFx.h"
#include "UserLuaConsole.h"

namespace Moho {
namespace {
// Sim scripts can run before the first user state, or survive a change of
// player. Resolve their owner at the call, never cache it in the sim VM.
GameLightFx* Bound(lua_State* L) { return static_cast<GameLightFx*>(LuaBindingContext(L)); }
GameLightFx& Owner(lua_State* L) {
    if (auto* fx=Bound(L)) return *fx;
    return UserLuaConsole::Current().Lighting();
}
int Enable(lua_State* L) {                                                     // 0xc98260, 0xc982d0
    auto& fx=Owner(L);
    // The PC looks up the sequence definitions in the user VM (0xc977e0).
    if (LuaArgument(L,1).ToInteger()==1) fx.Initialize(Bound(L)?L:UserLuaConsole::Current().Get());
    else fx.Shutdown();
    return 0;
}
int Start(lua_State* L) {                                                      // 0xc98360, 0xc983d0
    if (auto* name=LuaArgument(L,1).ToString()) Owner(L).StartSequence(name);
    return 0;
}
} // namespace

const LuaBinding GameLightFxBindings::bindings[2]={
    {"LightFxEnable","LightFXEnable - Enables/Disabled the LightFX system.",Enable},
    {"LightFxStartSequence","LightFxStartSequence - Starts a new lightfx sequence.",Start}
};

GameLightFxBindings::GameLightFxBindings(LuaInitGroups& groups,GameLightFx& fx):
    mEnable(groups.core,bindings[0],"<global>",nullptr,&fx),                    // 0xc98270
    mStart(groups.core,bindings[1],"<global>",nullptr,&fx) {}                   // 0xc98370

void GameLightFxBindings::Register(lua_State* L,GameLightFx& fx) {
    RegisterLuaBindings(L,bindings,2,&fx);
}
void GameLightFxBindings::RegisterSim(lua_State* L) {
    RegisterLuaBindings(L,bindings,2,nullptr);
}
} // namespace Moho
