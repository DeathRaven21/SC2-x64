#pragma once
#include <string>

namespace Moho {
struct EntityAttributes;
struct UnitAttributes;
struct SSTIUnitConstantData;
struct SUnitCreationData;
class RRuleGameRules;
class RAbilityBlueprint;
class RUnitBlueprint;
class Unit;

void InitializeUnitConstants(SSTIUnitConstantData&);                         // 0x68d250
void SetIntelRadii(EntityAttributes&,const RUnitBlueprint&);                // 0x7af370
void ApplyUnitAttributes(UnitAttributes&,RUnitBlueprint&,RRuleGameRules&);  // 0x7af210
void InitializeUnitAttributes(Unit&,const SUnitCreationData&);
void SetUnitConstructionCosts(Unit&);
void AddUnitAbility(Unit&,RAbilityBlueprint&,const std::string& slot);       // 0x799320
void InstallUnitAbilities(Unit&);
} // namespace Moho
