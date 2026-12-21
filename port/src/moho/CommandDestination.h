#pragma once
#include "SimulationCoords.h"

namespace Moho {
struct BuildOccupancy;
class Unit;

bool CommandAreaClear(const Unit&,gpg::Rect2i);                              // 0x79f000
bool CommandUnitsClear(const BuildOccupancy&,SOCellPos,const Unit* mover,
                       const Unit* ignored=nullptr);                          // 0x83ce80
bool AdjustCommandDestination(Unit&,gpg::Vector3&,const gpg::Rect2f& excluded,
                              bool fullMap,int step);                         // 0x701f40
} // namespace Moho
