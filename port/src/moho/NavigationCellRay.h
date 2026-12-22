#pragma once
#include "NavigationAgent.h"

namespace Moho {
SCoordsVec2 CellDirection(SOCellPos from,SOCellPos to);                       // 0xb5a450
std::uint8_t CellDirectionIndex(SOCellPos from,SOCellPos to);                  // 0xb5a0e0
std::uint8_t TurnPathDirection(std::uint8_t from,std::uint8_t to);             // 0xb5a150

struct NavigationCellRay {
    SOCellPos start{},step{},end{};
    SCoordsVec2 first{},delta{};
    std::uint8_t flags=0;
    void Initialize(SCoordsVec2 from,SCoordsVec2 to,float width);             // 0xb5a4f0
};
} // namespace Moho
