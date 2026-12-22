#pragma once
#include "LuaBinder.h"
#include "gpg/Geometry.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class Entity;

void SortEntitiesByDistanceXZ(Entity** first,Entity** last,gpg::Vector3 position,int budget); // 0x89b950

// Rectangle queries use the simulation occupancy grid and preserve its order.
class SimSpatialLuaBindings {
public:
    explicit SimSpatialLuaBindings(LuaInitGroups&,Sim* =nullptr);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
