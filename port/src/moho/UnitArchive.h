#pragma once

namespace Moho {
// Register the unit shell and its owned components before SER_RunHelpers.
// The enclosing world pre-registers the simulation and external owners.
void UNIT_RegisterArchive();
} // namespace Moho
