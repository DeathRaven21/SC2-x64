#include "AbilityWeapons.h"
#include "AbilityTypes.h"
#include "AiAttacker.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
void ApplyAbilityWeapons(Unit& unit,const RAbilityBlueprintWeaponEvent& event) {
    auto* attacker=unit.mAttacker;
    if (!attacker) return;
    if (event.mToggleType!=EAWTT_None) {
        bool enabled=event.mToggleType==EAWTT_EnableAll;
        auto count=attacker->WeaponCount();
        for (unsigned i=0;i<count;++i)
            if (auto* weapon=attacker->WeaponAt(i)) weapon->SetEnabled(enabled);
    }
    // Even redundant toggles notify Lua and change firing task state.
    for (const auto& label:event.mEnable)
        if (auto* weapon=attacker->WeaponByLabel(label)) weapon->SetEnabled(true);
    for (const auto& label:event.mDisable)
        if (auto* weapon=attacker->WeaponByLabel(label)) weapon->SetEnabled(false);
}

void CaptureAbilityWeapons(Unit& unit,std::vector<AbilityTaskWeaponState>& saved) {
    auto* attacker=unit.mAttacker;
    auto count=attacker?attacker->WeaponCount():0;
    saved.clear();
    saved.reserve(count);
    for (unsigned i=0;i<count;++i)
        if (auto* weapon=attacker->WeaponAt(i)) saved.push_back({weapon->mAttributes.Label(),weapon->mEnabled});
}

void RestoreAbilityWeapons(Unit& unit,const std::vector<AbilityTaskWeaponState>& saved) {
    auto* attacker=unit.mAttacker;
    if (!attacker) return;
    for (const auto& entry:saved)
        if (auto* weapon=attacker->WeaponByLabel(entry.mLabel)) weapon->SetEnabled(entry.mEnabled);
}
} // namespace Moho
