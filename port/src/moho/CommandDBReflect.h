#pragma once
#include "gpg/Archive.h"

namespace Moho {
class CUnitCommand;
gpg::WriteArchive& WriteOwnedCommand(gpg::WriteArchive&,CUnitCommand*,gpg::RRef*);
gpg::ReadArchive& ReadOwnedCommand(gpg::ReadArchive&,CUnitCommand*&,gpg::RRef*);

// Register command database construction and field transfer. The calling
// archive supplies the simulation root and the CUnitCommand body serializer.
void COMMANDDB_RegisterReflection();
} // namespace Moho
