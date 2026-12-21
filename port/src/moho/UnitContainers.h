#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
struct TrackedDamage;
void UNIT_RegisterContainers();
} // namespace Moho
namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::TrackedDamage> =
    ".PAUSUnitTrackedDamage@Moho@@";
} // namespace gpg
