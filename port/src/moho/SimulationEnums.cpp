#include "SimulationEnums.h"
#include "SerializedEnum.h"
#include <cstring>

namespace Moho {

const char* PathMoveTypeName(EPathMoveType type) {
    switch (type) {
        case PMT_Land_Small_Water_Surface: return "Land_Small_Water_Surface_ShoreLine";
        case PMT_Land_Medium: return "Land_Medium";
        case PMT_Land_Large_Water_Abyss: return "Land_Large_Water_Abyss_ShoreLine";
        case PMT_Land_Large_Water_Floor: return "Land_Large_Water_SeaFloor";
        case PMT_Land_Medium_Water_Surface: return "Land_Medium_Water_Surface";
        case PMT_Air: return "Air";
        case PMT_Invalid: return "Invalid";
        default: return "???";
    }
}

const char* LayerName(ELayer layer) {
    // The x86 jump table handles only the 17 indices from 0 through 16.
    switch (layer) {
        case LAYER_None: return "None";
        case LAYER_Land: return "Land";
        case LAYER_Seabed: return "Seabed";
        case LAYER_Sub: return "Sub";
        case LAYER_Water: return "Water";
        case LAYER_Air: return "Air";
        default: return "";
    }
}

ELayer ParseLayer(const char* name) {
    for (auto layer:{LAYER_Land,LAYER_Seabed,LAYER_Sub,LAYER_Water,LAYER_Air})
        if (!_stricmp(name,LayerName(layer))) return layer;
    return LAYER_None;
}

void SIM_RegisterEnums() {
    using detail::RegisterSerializedEnum;
    // 0x53dd80, 0x53de40, 0x5407b0, 0x5407d0
    static constexpr gpg::REnumValue alliance[]={
        {ALLIANCE_Neutral,"ALLIANCE_Neutral"},
        {ALLIANCE_Ally,"ALLIANCE_Ally"},
        {ALLIANCE_Enemy,"ALLIANCE_Enemy"}
    };
    RegisterSerializedEnum<EAlliance>("EAlliance",".?AW4EAlliance@Moho@@",
        "ALLIANCE_",alliance);

    // 0x53dff0, 0x53e0b0, 0x540820, 0x540840
    static constexpr gpg::REnumValue impactType[]={
        {IMPACT_Invalid,"IMPACT_Invalid"},
        {IMPACT_Terrain,"IMPACT_Terrain"},
        {IMPACT_Water,"IMPACT_Water"},
        {IMPACT_Air,"IMPACT_Air"},
        {IMPACT_Underwater,"IMPACT_Underwater"},
        {IMPACT_Projectile,"IMPACT_Projectile"},
        {IMPACT_ProjectileUnderwater,"IMPACT_ProjectileUnderwater"},
        {IMPACT_Prop,"IMPACT_Prop"},
        {IMPACT_Shield,"IMPACT_Shield"},
        {IMPACT_Unit,"IMPACT_Unit"},
        {IMPACT_UnitAir,"IMPACT_UnitAir"},
        {IMPACT_UnitUnderwater,"IMPACT_UnitUnderwater"}
    };
    RegisterSerializedEnum<EImpactType>("EImpactType",".?AW4EImpactType@Moho@@",
        "IMPACT_",impactType);

    // 0x53e5c0, 0x53e680, 0x540890, 0x5408b0
    static constexpr gpg::REnumValue collisionTestType[]={
        {COLLISIONTEST_Unit,"COLLISIONTEST_Unit"},
        {COLLISIONTEST_Projectile,"COLLISIONTEST_Projectile"},
        {COLLISIONTEST_Prop,"COLLISIONTEST_Prop"},
        {COLLISIONTEST_Shield,"COLLISIONTEST_Shield"},
        {COLLISIONTEST_Script,"COLLISIONTEST_Script"},
        {COLLISIONTEST_None,"COLLISIONTEST_None"}
    };
    RegisterSerializedEnum<ECollisionTestType>("ECollisionTestType",".?AW4ECollisionTestType@Moho@@",
        "COLLISIONTEST_",collisionTestType);

    // 0x53e950, 0x53ea10, 0x540900, 0x540920
    static constexpr gpg::REnumValue visibilityMode[]={
        {VIZMODE_Always,"VIZMODE_Always"},
        {VIZMODE_Never,"VIZMODE_Never"},
        {VIZMODE_Intel,"VIZMODE_Intel"}
    };
    RegisterSerializedEnum<EVisibilityMode>("EVisibilityMode",".?AW4EVisibilityMode@Moho@@",
        "VIZMODE_",visibilityMode);

    // 0x53ebc0, 0x53ec70, 0x540970, 0x540990
    RegisterSerializedEnum<ESiloType>("ESiloType",".?AW4ESiloType@Moho@@");

    // 0x53ece0, 0x53eda0, 0x5409e0, 0x540a00
    static constexpr gpg::REnumValue intel[]={
        {INTEL_None,"INTEL_None"},
        {INTEL_Vision,"INTEL_Vision"},
        {INTEL_WaterVision,"INTEL_WaterVision"},
        {INTEL_Radar,"INTEL_Radar"},
        {INTEL_Sonar,"INTEL_Sonar"},
        {INTEL_Omni,"INTEL_Omni"},
        {INTEL_RadarStealthField,"INTEL_RadarStealthField"},
        {INTEL_SonarStealthField,"INTEL_SonarStealthField"},
        {INTEL_CloakField,"INTEL_CloakField"},
        {INTEL_Jammer,"INTEL_Jammer"},
        {INTEL_Spoof,"INTEL_Spoof"},
        {INTEL_Cloak,"INTEL_Cloak"},
        {INTEL_RadarStealth,"INTEL_RadarStealth"},
        {INTEL_SonarStealth,"INTEL_SonarStealth"}
    };
    RegisterSerializedEnum<EIntel>("EIntel",".?AW4EIntel@Moho@@",
        "INTEL_",intel);

    // 0x53f370, 0x53f430, 0x540a50, 0x540a70
    static constexpr gpg::REnumValue threatType[]={
        {THREATTYPE_Overall,"THREATTYPE_Overall"},
        {THREATTYPE_OverallNotAssigned,"THREATTYPE_OverallNotAssigned"},
        {THREATTYPE_Structures,"THREATTYPE_Structures"},
        {THREATTYPE_Naval,"THREATTYPE_Naval"},
        {THREATTYPE_Air,"THREATTYPE_Air"},
        {THREATTYPE_Land,"THREATTYPE_Land"},
        {THREATTYPE_AntiAir,"THREATTYPE_AntiAir"},
        {THREATTYPE_AntiSurface,"THREATTYPE_AntiSurface"},
        {THREATTYPE_StructureAntiAir,"THREATTYPE_StructureAntiAir"},
        {THREATTYPE_StructureAntiSurface,"THREATTYPE_StructureAntiSurface"},
        {THREATTYPE_Economy,"THREATTYPE_Economy"}
    };
    RegisterSerializedEnum<EThreatType>("EThreatType",".?AW4EThreatType@Moho@@",
        "THREATTYPE_",threatType);

    // 0x53f8e0, 0x53f9a0, 0x540ac0, 0x540ae0
    static constexpr gpg::REnumValue pathMoveType[]={
        {PMT_Land_Small_Water_Surface,"PMT_Land_Small_Water_Surface"},
        {PMT_Land_Medium,"PMT_Land_Medium"},
        {PMT_Land_Large_Water_Abyss,"PMT_Land_Large_Water_Abyss"},
        {PMT_Land_Large_Water_Floor,"PMT_Land_Large_Water_Floor"},
        {PMT_Land_Medium_Water_Surface,"PMT_Land_Medium_Water_Surface"},
        {PMT_Air,"PMT_Air"},
        {PMT_Count,"PMT_Count"},
        {PMT_Invalid,"PMT_Invalid"}
    };
    RegisterSerializedEnum<EPathMoveType>("EPathMoveType",".?AW4EPathMoveType@Moho@@",
        "PMT_",pathMoveType);

    // 0x53fd90, 0x53fe50, 0x540b30, 0x540b50
    static constexpr gpg::REnumValue abilityStateType[]={
        {EAST_Ready,"EAST_Ready"},
        {EAST_Activated,"EAST_Activated"},
        {EAST_InCooldown,"EAST_InCooldown"},
        {EAST_Interrupted,"EAST_Interrupted"}
    };
    RegisterSerializedEnum<EAbilityStateType>("EAbilityStateType",".?AW4EAbilityStateType@Moho@@",
        "EAST_",abilityStateType);

    // 0x542520, 0x5425e0, 0x5435b0, 0x5435d0
    static constexpr gpg::REnumValue layer[]={
        {LAYER_None,"LAYER_None"},
        {LAYER_Land,"LAYER_Land"},
        {LAYER_Seabed,"LAYER_Seabed"},
        {LAYER_Sub,"LAYER_Sub"},
        {LAYER_Water,"LAYER_Water"},
        {LAYER_Air,"LAYER_Air"},
        {LAYER_All,"LAYER_All"}
    };
    RegisterSerializedEnum<ELayer>("ELayer",".?AW4ELayer@Moho@@",
        "LAYER_",layer);
}

} // namespace Moho
