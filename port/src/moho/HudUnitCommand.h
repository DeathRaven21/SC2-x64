#pragma once
#include "ResourceId.h"

namespace Moho::ui {
struct HudUnitCommand {
    unsigned command=0x80000000u;
    RResId ability;
    RResId GetAbility() const { return ability; }                               // 0xbc2820
};
} // namespace Moho::ui
