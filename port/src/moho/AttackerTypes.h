#pragma once
#include "gpg/Archive.h"

namespace Moho {
class IAiAttacker;

// The attacker interface carries a broadcaster. Weapons refer to the
// concrete attacker without owning it.
void ATTACKER_RegisterTypes();
gpg::ReadArchive& ReadAttacker(gpg::ReadArchive&,IAiAttacker*&,gpg::RRef*);
gpg::WriteArchive& WriteAttacker(gpg::WriteArchive&,IAiAttacker*,gpg::RRef*);
} // namespace Moho
