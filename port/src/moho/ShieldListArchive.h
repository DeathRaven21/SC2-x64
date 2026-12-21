#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class Shield;
class Sim;

void SHIELD_RegisterListArchive();
void WriteShields(gpg::WriteArchive&,const Sim&);
void ReadShields(gpg::ReadArchive&,Sim&);
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::Shield> = ".PAVShield@Moho@@";
} // namespace gpg
