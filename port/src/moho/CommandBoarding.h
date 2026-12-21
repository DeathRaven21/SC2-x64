#pragma once
#include "SimulationCoords.h"

namespace Moho {
class Unit;

bool FindBoardingCell(Unit& passenger,Unit& carrier,SOCellPos& cell);          // 0x702970
bool FindHullBoardingCell(Unit& passenger,Unit& carrier,SOCellPos& cell);      // 0x702e70
} // namespace Moho
