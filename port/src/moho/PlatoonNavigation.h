#pragma once
#include "SimulationCoords.h"

namespace Moho {
class Unit;
class Sim;
class STIMap;
gpg::Vector3 WorldSurfacePoint(const STIMap&,SOCellPos);                      // 0x83ab50
bool FindWaterCell(const Sim&,SOCellPos&,int span);                          // 0x83b6a0

bool UnitCanPathTo(const Unit&,int x,int z);                                   // 0x83b0f0
} // namespace Moho
