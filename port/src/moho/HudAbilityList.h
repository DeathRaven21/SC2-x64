#pragma once
#include "ResourceId.h"
#include "STIUnitInfo.h"
#include <cstddef>
#include <vector>

namespace Moho::ui::command {
using Abilities=std::vector<UnitAbilityInfo>;
using Ids=std::vector<RResId>;
constexpr std::size_t maxAbilities=0xffffffffu/0x38u;                           // 0xbcf6c0

// The original keeps the capacity over refreshes and reuses the same
// selected ability list when the cursor moves between command buttons.
std::size_t NewCapacity(std::size_t size,std::size_t capacity);
Abilities::iterator Insert(Abilities&,std::size_t,const UnitAbilityInfo&);      // 0xbcf4d0
void Append(Abilities&,const UnitAbilityInfo&);                                // 0xbcf370
Abilities::iterator Erase(Abilities&,std::size_t first,std::size_t last);      // 0xbcf540
Ids::iterator Erase(Ids&,std::size_t);                                        // 0xbcf2c0
std::size_t Find(const std::vector<std::string>&,const char*);                // 0xbcfcf0
} // namespace Moho::ui::command
