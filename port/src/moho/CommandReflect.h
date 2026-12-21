#pragma once

namespace Moho {
// Complete CUnitCommand bodies, including borrowed simulation and unit links.
// Save and load the enclosing database after registering the simulation, the
// referenced units and any Lua state with their respective archives.
void COMMAND_RegisterReflection();
} // namespace Moho
