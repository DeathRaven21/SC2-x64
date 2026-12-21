#pragma once
#include "SimulationCoords.h"
#include "MathReflect.h"

namespace Moho {
class Unit;
class CUnitCommand;

struct NavigationGoal {
    NavigationGoal()=default;
    explicit NavigationGoal(SOCellPos p)                                      // 0x6666c0
        : area{p.x,p.z,p.x+1,p.z+1} {}
    NavigationGoal(gpg::Rect2i outer,gpg::Rect2i inner)                        // 0x6d9f30
        : area(outer),excluded(inner) {}
    Vector2f PointFor(const Unit&) const;                                     // 0x83aa80
    gpg::Rect2i area{},excluded{};
    ELayer layer=LAYER_None;                                                   // +0x20
};
static_assert(sizeof(NavigationGoal)==0x24);

SOCellPos TruncatedCell(const gpg::Vector3&);
SOCellPos CommandGoalCell(const CUnitCommand&,const Unit&);                    // 0x7f40f0
SOCellPos FootprintCell(const SFootprint&,const gpg::Vector3&);               // 0x63d530
gpg::Rect2f UnitSkirtBounds(const Unit&);                                      // 0x7992e0
bool WithinMap(const STIMap&,const gpg::Vector3&,float margin,bool fullMap);   // 0x703600
} // namespace Moho
