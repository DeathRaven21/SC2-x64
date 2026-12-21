#include "UnitEnums.h"
#include "SerializedEnum.h"
#include <iterator>

namespace Moho {
void UNIT_RegisterEnums() {
    // 0x598960, 0x59a500, 0x59a520, 0x615c20, 0x616b40 and 0x616b60
    using detail::RegisterSerializedEnum;
    // 0x613630..0x6138a0
    static constexpr gpg::REnumValue fire[]={
        {FIRESTATE_Mix,"FIRESTATE_Mix"},
        {FIRESTATE_ReturnFire,"FIRESTATE_ReturnFire"},
        {FIRESTATE_HoldFire,"FIRESTATE_HoldFire"},
        {FIRESTATE_HoldGround,"FIRESTATE_HoldGround"}
    };
    RegisterSerializedEnum<EFireState>("EFireState",".?AW4EFireState@Moho@@","FIRESTATE_",fire);

    // 0x592dc0
    static constexpr gpg::REnumValue movement[]={
        {RULEUMT_None,"RULEUMT_None"},
        {RULEUMT_Land,"RULEUMT_Land"},
        {RULEUMT_Air,"RULEUMT_Air"},
        {RULEUMT_Water,"RULEUMT_Water"},
        {RULEUMT_Biped,"RULEUMT_Biped"},
        {RULEUMT_SurfacingSub,"RULEUMT_SurfacingSub"},
        {RULEUMT_Amphibious,"RULEUMT_Amphibious"},
        {RULEUMT_Hover,"RULEUMT_Hover"},
        {RULEUMT_Jump,"RULEUMT_Jump"},
        {RULEUMT_AmphibiousFloating,"RULEUMT_AmphibiousFloating"},
        {RULEUMT_Special,"RULEUMT_Special"}
    };
    RegisterSerializedEnum<ERuleBPUnitMovementType>("ERuleBPUnitMovementType",
        ".?AW4ERuleBPUnitMovementType@Moho@@",nullptr,movement);

    // 0x594060
    static constexpr gpg::REnumValue toggle[]={
        {RULEUTC_ShieldToggle,"RULEUTC_ShieldToggle"},
        {RULEUTC_WeaponToggle,"RULEUTC_WeaponToggle"},
        {RULEUTC_JammingToggle,"RULEUTC_JammingToggle"},
        {RULEUTC_IntelToggle,"RULEUTC_IntelToggle"},
        {RULEUTC_ProductionToggle,"RULEUTC_ProductionToggle"},
        {RULEUTC_StealthToggle,"RULEUTC_StealthToggle"},
        {RULEUTC_GenericToggle,"RULEUTC_GenericToggle"},
        {RULEUTC_SpecialToggle,"RULEUTC_SpecialToggle"},
        {RULEUTC_CloakToggle,"RULEUTC_CloakToggle"}
    };
    RegisterSerializedEnum<ERuleBPUnitToggleCaps>("ERuleBPUnitToggleCaps",
        ".?AW4ERuleBPUnitToggleCaps@Moho@@",nullptr,toggle);

    // 0x594500
    static constexpr gpg::REnumValue restriction[]={
        {RULEUBR_None,"RULEUBR_None"},
        {RULEUBR_Bridge,"RULEUBR_Bridge"},
        {RULEUBR_OnMassDeposit,"RULEUBR_OnMassDeposit"},
        {RULEUBR_OnHydrocarbonDeposit,"RULEUBR_OnHydrocarbonDeposit"}
    };
    static detail::SerializedEnumInfo restrictionType(typeid(ERuleBPUnitBuildRestriction),
        "ERuleBPUnitBuildRestriction",
        ".?AW4ERuleBPUnitBuildRestriction@Moho@@",nullptr,restriction,std::size(restriction));

    // 0x594760
    static constexpr gpg::REnumValue experience[]={
        {RULEUET_Direct,"RULEUET_Direct"},
        {RULEUET_ByContribution,"RULEUET_ByContribution"},
        {RULEUET_ByDistance,"RULEUET_ByDistance"}
    };
    static detail::SerializedEnumInfo experienceType(typeid(ERuleBPUnitExperienceType),
        "ERuleBPUnitExperienceType",
        ".?AW4ERuleBPUnitExperienceType@Moho@@",nullptr,experience,std::size(experience));

    // 0x594960
    static constexpr gpg::REnumValue cost[]={
        {RULEUCF_UseRadius,"RULEUCF_UseRadius"},
        {RULEUCF_Small,"RULEUCF_Small"},
        {RULEUCF_Medium,"RULEUCF_Medium"},
        {RULEUCF_Large,"RULEUCF_Large"}
    };
    static detail::SerializedEnumInfo costType(typeid(ERuleBPUnitCostFieldSize),
        "ERuleBPUnitCostFieldSize",
        ".?AW4ERuleBPUnitCostFieldSize@Moho@@",nullptr,cost,std::size(cost));

    // 0x594bc0
    static constexpr gpg::REnumValue upgrade[]={
        {RULEUUT_None,"RULEUUT_None"},
        {RULEUUT_Weapon,"RULEUUT_Weapon"},
        {RULEUUT_Intel,"RULEUUT_Intel"},
        {RULEUUT_Other,"RULEUUT_Other"}
    };
    static detail::SerializedEnumInfo upgradeType(typeid(ERuleBPUnitUpgradeType),
        "ERuleBPUnitUpgradeType",
        ".?AW4ERuleBPUnitUpgradeType@Moho@@",nullptr,upgrade,std::size(upgrade));

    // 0x593320..0x593fe0, 0x10699c0 and 0x10699e0.
    static constexpr gpg::REnumValue caps[]={
        {RULEUCC_Move,"RULEUCC_Move"},
        {RULEUCC_Stop,"RULEUCC_Stop"},
        {RULEUCC_Attack,"RULEUCC_Attack"},
        {RULEUCC_Guard,"RULEUCC_Guard"},
        {RULEUCC_Patrol,"RULEUCC_Patrol"},
        {RULEUCC_KillSelf,"RULEUCC_KillSelf"},
        {RULEUCC_RetaliateToggle,"RULEUCC_RetaliateToggle"},
        {RULEUCC_Repair,"RULEUCC_Repair"},
        {RULEUCC_Capture,"RULEUCC_Capture"},
        {RULEUCC_Transport,"RULEUCC_Transport"},
        {RULEUCC_CallTransport,"RULEUCC_CallTransport"},
        {RULEUCC_Nuke,"RULEUCC_Nuke"},
        {RULEUCC_EMP,"RULEUCC_EMP"},
        {RULEUCC_Teleport,"RULEUCC_Teleport"},
        {RULEUCC_Ferry,"RULEUCC_Ferry"},
        {RULEUCC_SiloBuildAntiNuke,"RULEUCC_SiloBuildAntiNuke"},
        {RULEUCC_SiloBuildRedirectNuke,"RULEUCC_SiloBuildRedirectNuke"},
        {RULEUCC_SiloBuildNuke,"RULEUCC_SiloBuildNuke"},
        {RULEUCC_SiloBuildEMP,"RULEUCC_SiloBuildEMP"},
        {RULEUCC_Sacrifice,"RULEUCC_Sacrifice"},
        {RULEUCC_Pause,"RULEUCC_Pause"},
        {RULEUCC_Dive,"RULEUCC_Dive"},
        {RULEUCC_Reclaim,"RULEUCC_Reclaim"},
        {RULEUCC_Dock,"RULEUCC_Dock"},
        {RULEUCC_Jump,"RULEUCC_Jump"},
        {RULEUCC_Escort,"RULEUCC_Escort"},
        {RULEUCC_Resurrect,"RULEUCC_Resurrect"},
        {RULEUCC_OpenVendor,"RULEUCC_OpenVendor"},
        {RULEUCC_Script,"RULEUCC_Script"},
        {RULEUCC_Ability,"RULEUCC_Ability"},
        {RULEUCC_FormAttack,"RULEUCC_FormAttack"},
        {RULEUCC_Invalid,"RULEUCC_Invalid"}
    };
    RegisterSerializedEnum<ERuleBPUnitCommandCaps>("ERuleBPUnitCommandCaps",
        ".?AW4ERuleBPUnitCommandCaps@Moho@@",nullptr,caps);

    // 0x613900..0x614e70, 0x106b940 and 0x106b960.
    static constexpr gpg::REnumValue states[]={
        {UNITSTATE_None,"UNITSTATE_None"},
        {UNITSTATE_Immobile,"UNITSTATE_Immobile"},
        {UNITSTATE_Moving,"UNITSTATE_Moving"},
        {UNITSTATE_Attacking,"UNITSTATE_Attacking"},
        {UNITSTATE_Guarding,"UNITSTATE_Guarding"},
        {UNITSTATE_Building,"UNITSTATE_Building"},
        {UNITSTATE_Upgrading,"UNITSTATE_Upgrading"},
        {UNITSTATE_WaitingForTransport,"UNITSTATE_WaitingForTransport"},
        {UNITSTATE_TransportLoading,"UNITSTATE_TransportLoading"},
        {UNITSTATE_TransportUnloading,"UNITSTATE_TransportUnloading"},
        {UNITSTATE_MovingDown,"UNITSTATE_MovingDown"},
        {UNITSTATE_MovingUp,"UNITSTATE_MovingUp"},
        {UNITSTATE_Patrolling,"UNITSTATE_Patrolling"},
        {UNITSTATE_Busy,"UNITSTATE_Busy"},
        {UNITSTATE_Attached,"UNITSTATE_Attached"},
        {UNITSTATE_BeingReclaimed,"UNITSTATE_BeingReclaimed"},
        {UNITSTATE_Repairing,"UNITSTATE_Repairing"},
        {UNITSTATE_BeingRepaired,"UNITSTATE_BeingRepaired"},
        {UNITSTATE_Diving,"UNITSTATE_Diving"},
        {UNITSTATE_Surfacing,"UNITSTATE_Surfacing"},
        {UNITSTATE_Teleporting,"UNITSTATE_Teleporting"},
        {UNITSTATE_Ferrying,"UNITSTATE_Ferrying"},
        {UNITSTATE_WaitForFerry,"UNITSTATE_WaitForFerry"},
        {UNITSTATE_AssistMoving,"UNITSTATE_AssistMoving"},
        {UNITSTATE_PathFinding,"UNITSTATE_PathFinding"},
        {UNITSTATE_ProblemGettingToGoal,"UNITSTATE_ProblemGettingToGoal"},
        {UNITSTATE_NeedToTerminateTask,"UNITSTATE_NeedToTerminateTask"},
        {UNITSTATE_Capturing,"UNITSTATE_Capturing"},
        {UNITSTATE_BeingCaptured,"UNITSTATE_BeingCaptured"},
        {UNITSTATE_Reclaiming,"UNITSTATE_Reclaiming"},
        {UNITSTATE_AssistingCommander,"UNITSTATE_AssistingCommander"},
        {UNITSTATE_Refueling,"UNITSTATE_Refueling"},
        {UNITSTATE_GuardBusy,"UNITSTATE_GuardBusy"},
        {UNITSTATE_ForceSpeedThrough,"UNITSTATE_ForceSpeedThrough"},
        {UNITSTATE_UnSelectable,"UNITSTATE_UnSelectable"},
        {UNITSTATE_LandingOnPlatform,"UNITSTATE_LandingOnPlatform"},
        {UNITSTATE_CannotFindPlaceToLand,"UNITSTATE_CannotFindPlaceToLand"},
        {UNITSTATE_BeingUpgraded,"UNITSTATE_BeingUpgraded"},
        {UNITSTATE_BeingBuilt,"UNITSTATE_BeingBuilt"},
        {UNITSTATE_NoReclaim,"UNITSTATE_NoReclaim"},
        {UNITSTATE_NoCost,"UNITSTATE_NoCost"},
        {UNITSTATE_BlockCommandQueue,"UNITSTATE_BlockCommandQueue"},
        {UNITSTATE_MakingAttackRun,"UNITSTATE_MakingAttackRun"},
        {UNITSTATE_HoldingPattern,"UNITSTATE_HoldingPattern"},
        {UNITSTATE_SiloBuildingAmmo,"UNITSTATE_SiloBuildingAmmo"},
        {UNITSTATE_Hunkered,"UNITSTATE_Hunkered"},
        {UNITSTATE_Jumping,"UNITSTATE_Jumping"},
        {UNITSTATE_InLinkup,"UNITSTATE_InLinkup"},
        {UNITSTATE_InKnockback,"UNITSTATE_InKnockback"},
        {UNITSTATE_Escorting,"UNITSTATE_Escorting"},
        {UNITSTATE_EscortBusy,"UNITSTATE_EscortBusy"},
        {UNITSTATE_Resurrectable,"UNITSTATE_Resurrectable"},
        {UNITSTATE_AltMotionEnabled,"UNITSTATE_AltMotionEnabled"},
        {UNITSTATE_Unpacking,"UNITSTATE_Unpacking"},
        {UNITSTATE_HasEngineerBuilding,"UNITSTATE_HasEngineerBuilding"}
    };
    RegisterSerializedEnum<EUnitState>("EUnitState",".?AW4EUnitState@Moho@@","UNITSTATE_",states);
}
} // namespace Moho
