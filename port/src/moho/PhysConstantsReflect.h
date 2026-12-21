#pragma once
#include "PhysConstants.h"
#include "gpg/Archive.h"
#include <memory>

namespace Moho {
void PHYS_RegisterReflection();                                                // 0x788910
SPhysConstants* ReadPhysConstants(gpg::ReadArchive&,gpg::RRef* owner);          // 0x7878a0
void ReadPhysConstants(gpg::ReadArchive&,std::unique_ptr<SPhysConstants>&,
                       gpg::RRef* owner);                                      // 0x88f770
void WritePhysConstants(gpg::WriteArchive&,SPhysConstants*,gpg::RRef* owner);   // 0x787900
void WritePhysConstants(gpg::WriteArchive&,const std::unique_ptr<SPhysConstants>&,
                        gpg::RRef* owner);                                     // 0x88f7e0
} // namespace Moho
