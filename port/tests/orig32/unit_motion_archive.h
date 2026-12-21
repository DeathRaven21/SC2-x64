#pragma once
#include "unit_motion_types.h"

namespace motion32 {
// The caller registers units, simulation, transforms, layer and economy.
inline void RegisterMotion() {
    RegisterEnums();
    for (U f:{0x107a700,0x107a720,0x107a760,0x107a7b0}) Call(f);
}
inline void FinishMotion() {
    for (U f:{0x10ae730,0x10ae700,0x10ae6a0}) Call(f);
    FinishEnums();
}
} // namespace motion32
