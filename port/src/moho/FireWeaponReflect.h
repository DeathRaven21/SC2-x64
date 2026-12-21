#pragma once
#include "gpg/Archive.h"

namespace Moho {
class CFireWeaponTask;
void FIRETASK_RegisterReflection();
// The owning weapon adopts the task. Its own weapon and unit links are
// unowned and can refer back to objects already being read.
gpg::ReadArchive& ReadOwnedFireTask(gpg::ReadArchive&,CFireWeaponTask*&,gpg::RRef*);
gpg::WriteArchive& WriteOwnedFireTask(gpg::WriteArchive&,CFireWeaponTask*,gpg::RRef*);
} // namespace Moho
