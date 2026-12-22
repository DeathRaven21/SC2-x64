#pragma once
#include "NavigationAgent.h"

namespace Moho {
struct PathGrid;
gpg::Vector3 RotateFormationPoint(gpg::Vector3,SCoordsVec2 pivot,float angle); // 0xb3d7c0
SCoordsVec2 RotateFormationOffset(SCoordsVec2,float heading);                 // 0xb38050
bool TestFormationSlot(const NavigationGroup&,NavigationGroupSlot&);          // 0xb38100
bool RepackFormationSlots(NavigationGroup&,bool force);                       // 0xb38cd0
void ClampFormationPosition(const PathGrid&,SCoordsVec2&);                   // 0xb548c0
void PlaceGridFormation(NavigationGroup&);                                   // 0xb3f520
void UpdateFormationSlots(NavigationGroup&);                                 // 0xb3f270
void BuildFormationRows(NavigationGroup&);                                    // 0xb382a0
void AssignFormationSlots(NavigationGroup&);                                 // 0xb388e0
void PlaceDirectFormation(NavigationGroup&);                                 // 0xb3f2a0
} // namespace Moho
