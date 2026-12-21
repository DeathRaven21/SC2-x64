#pragma once
#include "SimulationCoords.h"

namespace Moho {
class NavigationAgent;
class Sim;

bool FlightGoal(NavigationAgent&,SCoordsVec2& position,SCoordsVec2& direction); // 0xb378d0
bool FindDryCell(const Sim&,SOCellPos&);                                      // 0x83b3e0
bool FindLandingSite(const Sim&,gpg::Vector3&);                               // 0x83b890
} // namespace Moho