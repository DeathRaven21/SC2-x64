#pragma once

namespace Moho {
enum EFireState : int {
    FIRESTATE_Mix=-1,
    FIRESTATE_ReturnFire=0,
    FIRESTATE_HoldFire=1,
    FIRESTATE_HoldGround=2
};

enum ERuleBPUnitMovementType : int {
    RULEUMT_None=0,
    RULEUMT_Land=1,
    RULEUMT_Air=2,
    RULEUMT_Water=3,
    RULEUMT_Biped=4,
    RULEUMT_SurfacingSub=5,
    RULEUMT_Amphibious=6,
    RULEUMT_Hover=7,
    RULEUMT_Jump=8,
    RULEUMT_AmphibiousFloating=9,
    RULEUMT_Special=10
};

enum ERuleBPUnitToggleCaps : int {
    RULEUTC_ShieldToggle=1,
    RULEUTC_WeaponToggle=2,
    RULEUTC_JammingToggle=4,
    RULEUTC_IntelToggle=8,
    RULEUTC_ProductionToggle=16,
    RULEUTC_StealthToggle=32,
    RULEUTC_GenericToggle=64,
    RULEUTC_SpecialToggle=128,
    RULEUTC_CloakToggle=256
};

enum ERuleBPUnitBuildRestriction : int {
    RULEUBR_None=0,
    RULEUBR_Bridge=1,
    RULEUBR_OnMassDeposit=2,
    RULEUBR_OnHydrocarbonDeposit=3
};

enum ERuleBPUnitExperienceType : int {
    RULEUET_Direct=2,
    RULEUET_ByContribution=0,
    RULEUET_ByDistance=1
};

enum ERuleBPUnitCostFieldSize : int {
    RULEUCF_UseRadius=0,
    RULEUCF_Small=1,
    RULEUCF_Medium=2,
    RULEUCF_Large=3
};

enum ERuleBPUnitUpgradeType : int {
    RULEUUT_None=0,
    RULEUUT_Weapon=1,
    RULEUUT_Intel=2,
    RULEUUT_Other=3
};

// Command-capability masks in the registration order used by the game.
enum ERuleBPUnitCommandCaps : int {
    RULEUCC_Move=0x00000001,
    RULEUCC_Stop=0x00000002,
    RULEUCC_Attack=0x00000004,
    RULEUCC_Guard=0x00000008,
    RULEUCC_Patrol=0x00000010,
    RULEUCC_KillSelf=0x00040000,
    RULEUCC_RetaliateToggle=0x00000020,
    RULEUCC_Repair=0x00000040,
    RULEUCC_Capture=0x00000080,
    RULEUCC_Transport=0x00000100,
    RULEUCC_CallTransport=0x00000200,
    RULEUCC_Nuke=0x00000400,
    RULEUCC_EMP=0x00000800,
    RULEUCC_Teleport=0x00001000,
    RULEUCC_Ferry=0x00002000,
    RULEUCC_SiloBuildAntiNuke=0x00004000,
    RULEUCC_SiloBuildRedirectNuke=0x00008000,
    RULEUCC_SiloBuildNuke=0x00010000,
    RULEUCC_SiloBuildEMP=0x00020000,
    RULEUCC_Sacrifice=0x00080000,
    RULEUCC_Pause=0x00100000,
    RULEUCC_Dive=0x00200000,
    RULEUCC_Reclaim=0x00400000,
    RULEUCC_Dock=0x00800000,
    RULEUCC_Jump=0x01000000,
    RULEUCC_Escort=0x08000000,
    RULEUCC_Resurrect=0x10000000,
    RULEUCC_OpenVendor=0x20000000,
    RULEUCC_Script=0x02000000,
    RULEUCC_Ability=0x04000000,
    RULEUCC_FormAttack=0x40000000,
    RULEUCC_Invalid=int(0x80000000u)
};

// State ordinals select individual bits of the 64-bit ability masks.
enum EUnitState : int {
    UNITSTATE_None=0,
    UNITSTATE_Immobile=1,
    UNITSTATE_Moving=2,
    UNITSTATE_Attacking=3,
    UNITSTATE_Guarding=4,
    UNITSTATE_Building=5,
    UNITSTATE_Upgrading=6,
    UNITSTATE_WaitingForTransport=7,
    UNITSTATE_TransportLoading=8,
    UNITSTATE_TransportUnloading=9,
    UNITSTATE_MovingDown=10,
    UNITSTATE_MovingUp=11,
    UNITSTATE_Patrolling=12,
    UNITSTATE_Busy=13,
    UNITSTATE_Attached=14,
    UNITSTATE_BeingReclaimed=15,
    UNITSTATE_Repairing=16,
    UNITSTATE_BeingRepaired=17,
    UNITSTATE_Diving=18,
    UNITSTATE_Surfacing=19,
    UNITSTATE_Teleporting=20,
    UNITSTATE_Ferrying=21,
    UNITSTATE_WaitForFerry=22,
    UNITSTATE_AssistMoving=23,
    UNITSTATE_PathFinding=24,
    UNITSTATE_ProblemGettingToGoal=25,
    UNITSTATE_NeedToTerminateTask=26,
    UNITSTATE_Capturing=27,
    UNITSTATE_BeingCaptured=28,
    UNITSTATE_Reclaiming=29,
    UNITSTATE_AssistingCommander=30,
    UNITSTATE_Refueling=31,
    UNITSTATE_GuardBusy=32,
    UNITSTATE_ForceSpeedThrough=33,
    UNITSTATE_UnSelectable=34,
    UNITSTATE_LandingOnPlatform=35,
    UNITSTATE_CannotFindPlaceToLand=36,
    UNITSTATE_BeingUpgraded=37,
    UNITSTATE_BeingBuilt=38,
    UNITSTATE_NoReclaim=39,
    UNITSTATE_NoCost=40,
    UNITSTATE_BlockCommandQueue=41,
    UNITSTATE_MakingAttackRun=42,
    UNITSTATE_HoldingPattern=43,
    UNITSTATE_SiloBuildingAmmo=44,
    UNITSTATE_Hunkered=45,
    UNITSTATE_Jumping=46,
    UNITSTATE_InLinkup=47,
    UNITSTATE_InKnockback=48,
    UNITSTATE_Escorting=49,
    UNITSTATE_EscortBusy=50,
    UNITSTATE_Resurrectable=51,
    UNITSTATE_AltMotionEnabled=52,
    UNITSTATE_Unpacking=53,
    UNITSTATE_HasEngineerBuilding=54
};

void UNIT_RegisterEnums();
} // namespace Moho
