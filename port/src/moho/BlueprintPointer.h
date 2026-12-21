#pragma once
#include "Blueprint.h"
#include "gpg/RPointerType.h"

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::RBlueprint>
    = ".PAVRBlueprint@Moho@@";
} // namespace gpg

namespace Moho {
gpg::RType* BlueprintPointerType();                                            // 0x607820
const char* EntityCategoryStorageName();                                       // 0x606ee0
} // namespace Moho
