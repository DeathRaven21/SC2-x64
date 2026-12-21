#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class IAniManipulator;

// The high bit gates a bone. 0x7148b0 reads the last word through
// ReadShort, leaving the lower binding bits and signed value opaque.
struct SAniManipBinding {
    int index=-1;
    unsigned short flags=0;
    short extra=0;
};
void ANIBINDING_RegisterReflection();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::IAniManipulator> =
    ".PAVIAniManipulator@Moho@@";
} // namespace gpg
