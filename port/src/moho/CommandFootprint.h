#pragma once
#include "SimulationCoords.h"

namespace Moho {
struct BuildOccupancy;
class Unit;

bool CellIntersects(const gpg::Rect2i&,SOCellPos,bool strict);                 // 0x700f80
bool FootprintPathClear(const BuildOccupancy&,const Unit&,SOCellPos start,
                        SOCellPos end);                                        // 0x83cba0
bool UnitPathClear(const Unit&,const gpg::Vector3& destination);                // 0x701250
bool CommandCenterClear(const BuildOccupancy&,const Unit&,SCoordsVec2);         // 0x83d190
bool UnitPositionClear(const Unit&);                                           // 0x702850
} // namespace Moho
