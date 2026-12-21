#pragma once
#include "gpg/Archive.h"

namespace Moho {
class SimArmy;

void ARMY_RegisterSim();
gpg::ReadArchive& ReadSimArmy(gpg::ReadArchive&,SimArmy*&,gpg::RRef* owner);   // 0x63ca60
gpg::WriteArchive& WriteSimArmy(gpg::WriteArchive&,SimArmy*,gpg::RRef* owner); // 0x63cac0
} // namespace Moho
