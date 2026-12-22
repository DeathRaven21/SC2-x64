#pragma once
#include "LuaBinder.h"

namespace Moho {
class OptionsMenu;

class OptionsMenuBindings {
public:
    OptionsMenuBindings(LuaInitGroups&,OptionsMenu&);
    static void Register(lua_State*,OptionsMenu&);
private:
    CScrLuaBinder setValue,showBindings;
};
} // namespace Moho
