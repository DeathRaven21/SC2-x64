#pragma once
#include "NavigationGoal.h"
#include "LuaVectors.h"

namespace Moho {

// The archive descriptor retains the original name SNavGoal.
using SNavGoal=NavigationGoal;
using SPointVector=PointVector;
static_assert(sizeof(SNavGoal)==36 && sizeof(SPointVector)==24);

void COORDS_RegisterReflection();

} // namespace Moho
