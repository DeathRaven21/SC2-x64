#pragma once
#include "SimulationCoords.h"

namespace Moho {
class Unit;
class Entity;
struct SpatialHit;
struct BuildOccupancy;
namespace draw { struct Box3f; }

const Unit* FacingPriority(const Unit&,const Unit&);                           // 0x705530
bool UnitHasPathPriority(const Unit&,const Unit&);                             // 0x79bc50
bool IgnorePathUnit(const Unit&,const Unit* other,int mode);                   // 0x7058f0
int PathUnitSize(const Unit&);                                                // 0x799280
bool IntersectPathBox(Entity&,const draw::Box3f&,SpatialHit&);                 // 0x761700
bool PathUnitBlocked(const BuildOccupancy&,SOCellPos,const Unit&,int mode);    // 0x83d230
bool PathUnitBlocked(const Unit&,gpg::Vector3);                                // 0x7011a0
} // namespace Moho