#pragma once
#include "EntityIntel.h"
#include "gpg/Archive.h"

namespace Moho {
void RECON_RegisterTypes();
void INTEL_RegisterHandles();
void ReadIntel(gpg::ReadArchive&,std::unique_ptr<CIntel>&,gpg::RRef* owner);
void WriteIntel(gpg::WriteArchive&,CIntel*,gpg::RRef* owner);
void ReadSensor(gpg::ReadArchive&,std::unique_ptr<CIntelPosHandle>&,gpg::RRef* owner);
void WriteSensor(gpg::WriteArchive&,CIntelPosHandle*,gpg::RRef* owner);
void ReadReconDB(gpg::ReadArchive&,IAiReconDB*&,gpg::RRef* owner);
void WriteReconDB(gpg::WriteArchive&,IAiReconDB*,gpg::RRef* owner);
} // namespace Moho
