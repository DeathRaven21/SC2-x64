#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class IEffect;
void EFFECT_RegisterManagerArchive();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::IEffect> = ".PAVIEffect@Moho@@";
} // namespace gpg
