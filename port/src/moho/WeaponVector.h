#pragma once
#include "WeaponBlueprint.h"
#include "gpg/RPointerType.h"
#include "gpg/RVectorType.h"

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::RWeaponBlueprint>
    = ".PAVRWeaponBlueprint@Moho@@";

// These archives contain direct references to catalog objects. The element
// type's value serializer is bypassed by both original vector callbacks.
template<> void RVectorType<Moho::RWeaponBlueprint*>::Load(ReadArchive*,void*,int,RRef*);
template<> void RVectorType<Moho::RWeaponBlueprint*>::Save(WriteArchive*,void*,int,RRef*);
} // namespace gpg

namespace Moho {
void WEAPON_RegisterPointerVector();

gpg::ReadArchive& ReadWeaponPointer(gpg::ReadArchive&,RWeaponBlueprint*&,gpg::RRef* owner);
gpg::WriteArchive& WriteWeaponPointer(gpg::WriteArchive&,RWeaponBlueprint*,gpg::RRef* owner);
} // namespace Moho
