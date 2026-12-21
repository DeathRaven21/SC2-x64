#pragma once
#include <cstdint>
#include <string>

namespace Moho {
class Unit;
class LuaObject;
class CUnitCostumeTask;
struct UnitAbilityInfo;

void ToggleUnitScriptBit(Unit&,int index);                                    // 0x799140
void SetCommandPaused(Unit&,bool);                                            // 0x799060
bool HasAnyUnitState(const Unit&,std::uint64_t mask);                         // 0x794990
UnitAbilityInfo* FindUnitAbility(Unit&,unsigned index);                        // 0x6b0190
UnitAbilityInfo* FindUnitAbility(Unit&,const std::string& resourceId);         // 0x7993c0
UnitAbilityInfo* FindUnitAbilitySlot(Unit&,const std::string& name);           // 0x799470

// 0x6d3f30 permits an AbilitySlot fallback. 0x6b0370 reads only AbilityId.
UnitAbilityInfo* SelectCommandAbility(Unit&,const LuaObject&,bool allowSlot);
// A toggle may wake an existing task instead of creating one.
bool CanStartAbility(Unit&,const LuaObject&);
CUnitCostumeTask* CreateCommandCostume(Unit&,const LuaObject&);
} // namespace Moho
