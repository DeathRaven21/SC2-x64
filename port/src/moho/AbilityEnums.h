#pragma once
namespace Moho {
enum EAbilityCommandType : int {
    EACT_Immediate=0,EACT_Toggle=1,EACT_CommandMode=2
};
enum EAbilityActivateConditionType : int {
    EAACT_None=0,EAACT_Resource=1,EAACT_BuildProgress=2,EAACT_CheckUnitState=3
};
// The original token for 16 is spelled "Nuetral".
enum EAbilityUICommandTargetType : int {
    EAUICTT_None=1,EAUICTT_Ground=2,EAUICTT_Friendly=4,
    EAUICTT_Enemy=8,EAUICTT_Nuetral=16,EAUICTT_Prop=32
};
enum EAbilityWeaponToggleType : int {
    EAWTT_None=0,EAWTT_EnableAll=1,EAWTT_DisableAll=2
};

void ABILITY_RegisterEnums();                                                 // 0x1068090..0x10680f0
} // namespace Moho
