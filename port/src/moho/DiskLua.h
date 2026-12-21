#pragma once
#include "LuaBindings.h"
#include <array>
#include <cstdint>

namespace Moho {
extern const LuaBinding DiskBindings[6];
void DISK_RegisterLua(lua_State* state);
namespace disk {
std::array<unsigned,7> LocalWriteTime(uint64_t fileTime);
}
} // namespace Moho
