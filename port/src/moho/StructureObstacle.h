#pragma once
#include "SimulationCoords.h"

namespace Moho {
class Sim;
class REntityBlueprint;
bool ApplyStructureObstacle(Sim&,REntityBlueprint&,gpg::Rect2i);               // 0x83aba0
bool ApplyStructureObstacle(Sim&,REntityBlueprint&,SOCellPos);                 // 0x83aeb0
bool HasStructureObstacle(const Sim&,SOCellPos);                              // 0xb4c5c0
bool RemoveStructureObstacle(Sim&,SOCellPos);                                 // 0x83af20
bool RemoveStructureObstacle(Sim&,int x,int z);                               // 0x83aef0
} // namespace Moho
