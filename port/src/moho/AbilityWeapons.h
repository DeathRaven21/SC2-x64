#pragma once
#include <string>
#include <vector>

namespace Moho {
class Unit;
struct RAbilityBlueprintWeaponEvent;

struct AbilityTaskWeaponState {
    std::string mLabel;
    bool mEnabled=false;
};

void ApplyAbilityWeapons(Unit&,const RAbilityBlueprintWeaponEvent&);            // 0x6b1cb0
void CaptureAbilityWeapons(Unit&,std::vector<AbilityTaskWeaponState>&);         // 0x6b1df0
void RestoreAbilityWeapons(Unit&,const std::vector<AbilityTaskWeaponState>&);   // 0x6b1fc0
} // namespace Moho
