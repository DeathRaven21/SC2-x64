#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class CDecalHandle;
void DECAL_RegisterHandleArchive();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CDecalHandle> =
    ".PAVCDecalHandle@Moho@@";
} // namespace gpg
