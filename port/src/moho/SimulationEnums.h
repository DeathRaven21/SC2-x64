#pragma once

namespace Moho {

enum EAlliance : int {
    ALLIANCE_Neutral=0,ALLIANCE_Ally=1,ALLIANCE_Enemy=2
};

enum EImpactType : int {
    IMPACT_Invalid=0,IMPACT_Terrain=1,IMPACT_Water=2,IMPACT_Air=3,IMPACT_Underwater=4,
    IMPACT_Projectile=5,IMPACT_ProjectileUnderwater=6,IMPACT_Prop=7,IMPACT_Shield=8,
    IMPACT_Unit=9,IMPACT_UnitAir=10,IMPACT_UnitUnderwater=11
};

enum ECollisionTestType : int {
    COLLISIONTEST_Unit=0,COLLISIONTEST_Projectile=1,COLLISIONTEST_Prop=2,
    COLLISIONTEST_Shield=3,COLLISIONTEST_Script=4,COLLISIONTEST_None=5
};

enum EVisibilityMode : int {
    VIZMODE_Always=2,VIZMODE_Never=1,VIZMODE_Intel=4
};

// No named constants are registered by the original type.
enum ESiloType : int {};

enum EIntel : int {
    INTEL_None=0,INTEL_Vision=1,INTEL_WaterVision=2,INTEL_Radar=3,INTEL_Sonar=4,
    INTEL_Omni=5,INTEL_RadarStealthField=6,INTEL_SonarStealthField=7,INTEL_CloakField=8,
    INTEL_Jammer=9,INTEL_Spoof=10,INTEL_Cloak=11,INTEL_RadarStealth=12,
    INTEL_SonarStealth=13
};

enum EThreatType : int {
    THREATTYPE_Overall=0,THREATTYPE_OverallNotAssigned=1,THREATTYPE_Structures=2,
    THREATTYPE_Naval=3,THREATTYPE_Air=5,THREATTYPE_Land=4,THREATTYPE_AntiAir=6,
    THREATTYPE_AntiSurface=7,THREATTYPE_StructureAntiAir=8,
    THREATTYPE_StructureAntiSurface=9,THREATTYPE_Economy=10
};

enum EPathMoveType : int {
    PMT_Land_Small_Water_Surface=0,PMT_Land_Medium=1,PMT_Land_Large_Water_Abyss=2,
    PMT_Land_Large_Water_Floor=3,PMT_Land_Medium_Water_Surface=4,PMT_Air=5,PMT_Count=6,
    PMT_Invalid=7
};

enum EAbilityStateType : int {
    EAST_Ready=0,EAST_Activated=1,EAST_InCooldown=2,EAST_Interrupted=3
};

enum ELayer : int {
    LAYER_None=0,LAYER_Land=1,LAYER_Seabed=2,LAYER_Sub=4,LAYER_Water=8,LAYER_Air=16,
    LAYER_All=127
};

const char* PathMoveTypeName(EPathMoveType);                                   // 0x53fd30
const char* LayerName(ELayer);                                                 // 0x541930
ELayer ParseLayer(const char*);                                                // 0x5419a0
void SIM_RegisterEnums();

} // namespace Moho
