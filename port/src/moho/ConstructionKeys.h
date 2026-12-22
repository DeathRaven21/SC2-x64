#pragma once
#include <array>

struct lua_State;
namespace Moho::ui {
class Scene;
namespace construction {
// The native strip retains typed pointers. Only the blueprint names are
// required by the Lua key tables, including for the selected builder.
using SlotNames=std::array<const char*,10>;
void BuildModeLabels(lua_State* data,lua_State* client,Scene&,Scene* top,
                     const char* builder,const SlotNames&);                     // 0xbd5860
} // namespace construction
} // namespace Moho::ui
