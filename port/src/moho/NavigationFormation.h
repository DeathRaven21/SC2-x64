#pragma once
#include "NavigationAgent.h"

namespace Moho {
void StopFormation(NavigationGroup&,bool success);                            // 0xb3d720
void DeactivateFormation(NavigationGroup&);                                  // 0xb3d700
bool FormationMoving(const NavigationGroup&);                                // 0xb3da20
void ReleaseFormationMembers(NavigationGroup&);                               // 0xb3da60
unsigned FormationSlot(const NavigationGroup&,const NavigationAgent*);       // 0xb3d780
bool CheckFormationArrival(NavigationGroup&);                                // 0xb3dae0
void UpdateFormationSpeed(NavigationGroup&);                                 // 0xb3dc50
bool SelectFormationLeader(NavigationGroup&);                                // 0xb3de40
bool AdvanceFormation(NavigationGroup&,float dt);                            // 0xb3e5f0
bool TickFormation(NavigationGroup&,float dt);                               // 0xb3d8e0
} // namespace Moho
