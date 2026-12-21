#pragma once
#include "AimManipulator.h"

namespace Moho {
const RProjectileBlueprint* ReadProjectileBlueprint(gpg::ReadArchive&,gpg::RRef* owner); // 0x70b4d0
void WriteProjectileBlueprint(gpg::WriteArchive&,const RProjectileBlueprint*,gpg::RRef* owner); // 0x70b530
void AIM_RegisterReflection();
} // namespace Moho
