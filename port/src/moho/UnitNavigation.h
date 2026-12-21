#pragma once
#include "CommandPath.h"
#include "UnitEnums.h"

namespace Moho {
class NavigationAgent;

const PathGrid* AgentCosts(const NavigationAgent&);                             // 0xb377c0
const PathGrid* AgentRegions(const NavigationAgent&);                           // 0xb37810
void SetAgentCosts(NavigationAgent&,const PathGrid*);                           // 0xb37730
void SetAgentRegions(NavigationAgent&,const PathGrid*);                         // 0x794f60
bool PathMoveForUnit(const Sim&,EPathMoveType&,int size,ERuleBPUnitMovementType); // 0x83bd70
bool PreferLandPath(const Sim&,EPathMoveType&,SOCellPos from,SOCellPos to);     // 0x83be40
void UnregisterUnitNavigation(Unit&);                                         // 0x7989d0
void RegisterUnitNavigation(Unit&);                                           // 0x7989f0
void ChangeMovement(Unit&,ERuleBPUnitMovementType);                            // 0x79a640
} // namespace Moho
