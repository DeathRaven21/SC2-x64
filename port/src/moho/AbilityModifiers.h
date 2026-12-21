#pragma once
#include "AbilityEnableState.h"
#include <vector>

namespace Moho {
class Unit;
class RAbilityBlueprint;
struct RAbilityBlueprintAbilityStateEvent;
struct RAbilityBlueprintResourceEvent;

bool ApplyAbilityResources(Unit&,const RAbilityBlueprint&,const RAbilityBlueprintResourceEvent&); // 0x6b1aa0
void CaptureAbilityStates(Unit&,std::vector<AbilityEnableState>&);              // 0x6b2010
void RestoreAbilityStates(Unit&,const std::vector<AbilityEnableState>&);        // 0x6b21c0
void ApplyAbilityStates(Unit&,const RAbilityBlueprintAbilityStateEvent&);       // 0x6b2210
} // namespace Moho
