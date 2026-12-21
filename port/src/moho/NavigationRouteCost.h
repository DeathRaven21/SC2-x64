#pragma once
#include "NavigationAgent.h"

namespace Moho {
float EstimateCellDistance(SOCellPos,SOCellPos);                              // 0x6bbfa0
std::uint16_t RouteCostAt(const NavigationRoute&,std::uint32_t id,SOCellPos); // 0xb4e6e0
} // namespace Moho
