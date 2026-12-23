#pragma once
#include "LuaBinder.h"

namespace Moho {
class GameLightFx;

// User closures borrow their owner's state. Sim closures follow the active player.
class GameLightFxBindings {
public:
    GameLightFxBindings(LuaInitGroups&,GameLightFx&);
    static const LuaBinding bindings[2];
    static void Register(lua_State*,GameLightFx&);
    static void RegisterSim(lua_State*);
private:
    CScrLuaBinder mEnable,mStart;
};
} // namespace Moho
