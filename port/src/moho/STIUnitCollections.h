#pragma once
#include "STIUnitInfo.h"
#include "gpg/managed_fastvector.h"

namespace Moho {
using STIUnitWeapons=gpg::managed_fastvector_n<UnitWeaponInfo,1>;               // 0x68cc90
using STIUnitAbilities=gpg::managed_fastvector_n<UnitAbilityInfo,1>;            // 0x68cd20
using STIUnitUpgrades=gpg::managed_fastvector_n<UnitUpgrade,4>;                // 0x68cd40

void STI_RegisterUnitCollections();
} // namespace Moho
