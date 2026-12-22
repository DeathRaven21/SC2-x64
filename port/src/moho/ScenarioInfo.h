#pragma once
#include "LuaObject.h"
#include <string>

namespace Moho {
// The returned ScenarioInfo belongs to the caller's script state.
LuaObject ReadScenarioInfo(lua_State*,const std::string& path);                // 0xa81100
}
