#pragma once
#include "SimulationEnums.h"
#include "gpg/Geometry.h"

namespace Moho {
class Unit;
void UpdateUnitTerrain(Unit&,const gpg::Vector3&);                             // 0x79c720
unsigned NavigationLayer(ELayer);                                             // 0x798950
void ChangeUnitLayer(Unit&,ELayer);                                           // 0x79ed80
void RefreshNavigationLayer(Unit&);                                           // 0x7989a0
} // namespace Moho
