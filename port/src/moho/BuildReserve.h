#pragma once
#include "MathReflect.h"
#include "ScopedWeakPtr.h"
#include <map>

namespace Moho {
class Unit;
class CUnitCommand;

struct SBuildReserveInfo {
    ScopedWeakPtr<Unit> mUnit;                                                // +0x00
    ScopedWeakPtr<CUnitCommand> mCommand;                                     // +0x08
};

struct BuildCellLess {
    bool operator()(Vector2i a,Vector2i b) const {                            // 0x635600
        return a.x<b.x || (a.x==b.x && a.y<b.y);
    }
};
using BuildReserveMap=std::map<Vector2i,SBuildReserveInfo,BuildCellLess>;
void BUILD_RegisterReservations();
} // namespace Moho
