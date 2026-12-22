#pragma once
#include "LuaBindings.h"
#include <array>
#include <cstdint>

namespace Moho {
extern const LuaBinding DiskBindings[6];
void DISK_RegisterLua(lua_State* state);
struct DiskFileInfo;
namespace disk {
using WriteTime=std::array<unsigned,7> (*)(uint64_t);
std::array<unsigned,7> LocalWriteTime(uint64_t fileTime);
int PushFileInfo(lua_State*,const DiskFileInfo&,WriteTime=LocalWriteTime);
}
} // namespace Moho
