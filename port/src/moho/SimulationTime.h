#pragma once
#include "LuaBindings.h"

namespace Moho {

inline constexpr float SecondsPerTick=0.1f;                                   // 0x133d8f4
float GameSpeedMultiplier(int speed);                                         // 0x6129b0
int GameSpeedFromMultiplier(float value);                                     // 0x6129d0
extern const LuaBinding SecondsPerTickBinding;                                // 0x613290

} // namespace Moho
