#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class CEconomyEvent;
class Unit;

void ECON_RegisterEventArchive();
void UNIT_TransferEvents(gpg::ReadArchive&,Unit&);                              // 0x7a1d90
void UNIT_TransferEvents(gpg::WriteArchive&,Unit&);                             // 0x7a1d00
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CEconomyEvent> =
    ".PAVCEconomyEvent@Moho@@";
} // namespace gpg
