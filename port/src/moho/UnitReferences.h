#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class ReconBlip;
void UNIT_RegisterReferences();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::ReconBlip> =
    ".PAVReconBlip@Moho@@";
} // namespace gpg
