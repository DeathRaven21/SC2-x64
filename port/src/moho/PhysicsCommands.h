#pragma once
#include "LuaBinder.h"

namespace Moho {
class Sim;

void PHYS_RegisterCommands();
struct PhysicsLuaBindings {
    // The bound simulation must outlive the functions installed on its VM.
    PhysicsLuaBindings(LuaInitGroups&,Sim&);
    CScrLuaBinder gravity,waterDensity,airDensity;
};
} // namespace Moho
