#pragma once
#include <string>
#include <utility>

namespace Moho {
// Stored by jump and ability tasks. The lookup key is the resource name
// at +0x64 of RAbilityBlueprint, distinct from the unit's slot name.
struct AbilityEnableState {
    AbilityEnableState()=default;
    AbilityEnableState(std::string id,bool enabled)                             // 0x6b00a0
        : mAbilityId(std::move(id)),mEnabled(enabled) {}
    std::string mAbilityId;
    bool mEnabled=false;
};

void ABILITY_RegisterEnableState();
} // namespace Moho
