#pragma once
#include "gpg/Archive.h"

namespace Moho {
class Sim;

// The simulation is normally registered as the archive root. Child objects
// store a non-owning reference to that root.
void SIM_RegisterReflection();
gpg::ReadArchive& ReadSim(gpg::ReadArchive&,Sim*&,gpg::RRef* owner);          // 0x63cb90
gpg::WriteArchive& WriteSim(gpg::WriteArchive&,Sim*,gpg::RRef* owner);        // 0x63cbf0
} // namespace Moho
