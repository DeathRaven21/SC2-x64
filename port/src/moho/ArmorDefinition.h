#pragma once
#include <list>
#include <string>

struct lua_State;

namespace Moho {
// The remaining columns are verbatim damage modifier strings.
std::list<std::string> ArmorDefinition(lua_State*,const char* armorName);        // 0x624720
} // namespace Moho
