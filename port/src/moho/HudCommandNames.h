#pragma once
#include "UnitEnums.h"
#include <string>
#include <vector>

namespace Moho::ui {
// The PC command list uses display priority, not bit order.
std::vector<std::string> HudCommandNames(unsigned caps);                        // 0xbcbfa0
ERuleBPUnitCommandCaps HudCommandCap(const std::string& name);                  // 0xbcc8e0
} // namespace Moho::ui
