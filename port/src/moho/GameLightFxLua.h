#pragma once
#include "LuaBinder.h"

namespace Moho {
class GameLightFx;

// Both closures borrow the user VM's lighting owner.
class GameLightFxBindings {
public:
    GameLightFxBindings(LuaInitGroups&,GameLightFx&);
    static const LuaBinding bindings[2];
    static void Register(lua_State*,GameLightFx&);
private:
    CScrLuaBinder mEnable,mStart;
};
} // namespace Moho
