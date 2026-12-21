#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class CResearchCommand;
gpg::WriteArchive& WriteOwnedResearchCommand(gpg::WriteArchive&,CResearchCommand*,gpg::RRef*);
gpg::ReadArchive& ReadOwnedResearchCommand(gpg::ReadArchive&,CResearchCommand*&,gpg::RRef*);

void RESEARCH_RegisterArchive();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CResearchCommand>
    = ".PAVCResearchCommand@Moho@@";
} // namespace gpg
