#pragma once
#include "PhysBody.h"
#include "gpg/Archive.h"

namespace Moho {
void PHYS_RegisterBody();
void ReadPhysBody(gpg::ReadArchive&,std::unique_ptr<SPhysBody>&,gpg::RRef* owner);
void WritePhysBody(gpg::WriteArchive&,const std::unique_ptr<SPhysBody>&,gpg::RRef* owner);
} // namespace Moho
