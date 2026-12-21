#include "SkirmishEnums.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
#define TOKEN(x) {x,#x}

// 0x92ed40
constexpr gpg::REnumValue ConditionType[]={
    TOKEN(SKIRMISHCONDITION_MassGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_MassLessThan),
    TOKEN(SKIRMISHCONDITION_EnergyGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_EnergyLessThan),
    TOKEN(SKIRMISHCONDITION_CanAffordUnit),
    TOKEN(SKIRMISHCONDITION_NotCloseToAffordingUnit),
    TOKEN(SKIRMISHCONDITION_ReclaimableMassAroundBase),
    TOKEN(SKIRMISHCONDITION_MassStorageTypeGreaterThan),
    TOKEN(SKIRMISHCONDITION_EnergyStorageTypeGreaterThan),
    TOKEN(SKIRMISHCONDITION_MassStorageTypeLessThan),
    TOKEN(SKIRMISHCONDITION_EnergyStorageTypeLessThan),
    TOKEN(SKIRMISHCONDITION_UnitCapRatioGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_UnitCapRatioLessThan),
    TOKEN(SKIRMISHCONDITION_BaseStructuresMassValueGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_CategoryGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_CategoryLessThan),
    TOKEN(SKIRMISHCONDITION_BaseFactoriesGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_BaseFactoriesLessThan),
    TOKEN(SKIRMISHCONDITION_BaseFactoriesRatioGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_TargetBrainCategoryGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_TargetBrainCategoryLessThan),
    TOKEN(SKIRMISHCONDITION_UnfinishedStructuresAroundBase),
    TOKEN(SKIRMISHCONDITION_BaseEnemyUnitsInRangeGreaterThan),
    TOKEN(SKIRMISHCONDITION_BaseIsNaval),
    TOKEN(SKIRMISHCONDITION_BaseCanAffordUnit),
    TOKEN(SKIRMISHCONDITION_BaseUnitIdGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_BaseUnitIdLessThan),
    TOKEN(SKIRMISHCONDITION_BaseEngineerCountGreaterThan),
    TOKEN(SKIRMISHCONDITION_BaseEngineerCountLessThan),
    TOKEN(SKIRMISHCONDITION_BaseNeedsEngineer),
    TOKEN(SKIRMISHCONDITION_BaseNeedsEngineerBuilt),
    TOKEN(SKIRMISHCONDITION_BaseFriendlyUnitsNearbyGreaterThan),
    TOKEN(SKIRMISHCONDITION_BaseFriendlyUnitsNearbyLessThan),
    TOKEN(SKIRMISHCONDITION_BasePoolUnitsLessThan),
    TOKEN(SKIRMISHCONDITION_BasePoolUnitsGreaterThan),
    TOKEN(SKIRMISHCONDITION_BasePoolUnitRatioLessThan),
    TOKEN(SKIRMISHCONDITION_BaseNeedsMassExtractor),
    TOKEN(SKIRMISHCONDITION_BaseNeedsExpansionEngineer),
    TOKEN(SKIRMISHCONDITION_BaseNeedsDefenses),
    TOKEN(SKIRMISHCONDITION_BaseThreatGreaterThan),
    TOKEN(SKIRMISHCONDITION_BaseThreatLessThan),
    TOKEN(SKIRMISHCONDITION_TargetBrainThreatGreaterThan),
    TOKEN(SKIRMISHCONDITION_TargetBrainThreatLessThan),
    TOKEN(SKIRMISHCONDITION_UnitFactionCheck),
    TOKEN(SKIRMISHCONDITION_UnitBuildCheck),
    TOKEN(SKIRMISHCONDITION_FactoryCanBuildUpgradeModule),
    TOKEN(SKIRMISHCONDITION_BuilderIsNotInCategory),
    TOKEN(SKIRMISHCONDITION_EngineerBlueprintCanAfford),
    TOKEN(SKIRMISHCONDITION_EngineerBlueprintPositionQuery),
    TOKEN(SKIRMISHCONDITION_EngineerBlueprintDefensiveQuery),
    TOKEN(SKIRMISHCONDITION_AllBasesMassBuilt),
    TOKEN(SKIRMISHCONDITION_TestFlag),
    TOKEN(SKIRMISHCONDITION_NeedScouting),
    TOKEN(SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainMass),
    TOKEN(SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainEnergy),
    TOKEN(SKIRMISHCONDITION_LessEnergyIncomeThanDrain),
    TOKEN(SKIRMISHCONDITION_LessMassIncomeThanDrain),
    TOKEN(SKIRMISHCONDITION_IsSkirmishLandMap),
    TOKEN(SKIRMISHCONDITION_NotSkirmishLandMap),
    TOKEN(SKIRMISHCONDITION_IsSkirmishAmphibiousMap),
    TOKEN(SKIRMISHCONDITION_NotSkirmishAmphibiousMap),
    TOKEN(SKIRMISHCONDITION_ResearchRequired),
    TOKEN(SKIRMISHCONDITION_FogOfWarEnabled),
    TOKEN(SKIRMISHCONDITION_NeedRadar),
    TOKEN(SKIRMISHCONDITION_HasResearch),
    TOKEN(SKIRMISHCONDITION_NoRushTimeLessThan),
    TOKEN(SKIRMISHCONDITION_NoRushTimeGreaterThanOrEqual),
    TOKEN(SKIRMISHCONDITION_DifficultyLevelEqualTo)
};

// 0x930810
constexpr gpg::REnumValue BuildRelativeType[]={
    TOKEN(SKIRMISHBUILDREL_Closest),
    TOKEN(SKIRMISHBUILDREL_CenterPoint),
    TOKEN(SKIRMISHBUILDREL_None)
};

// 0x930a80
constexpr gpg::REnumValue BuildLocationType[]={
    TOKEN(SKIRMISHBUILDLOC_Engineer),
    TOKEN(SKIRMISHBUILDLOC_Base),
    TOKEN(SKIRMISHBUILDLOC_DefensivePoint),
    TOKEN(SKIRMISHBUILDLOC_MassPoint),
    TOKEN(SKIRMISHBUILDLOC_NavalMarker)
};

// 0x930db0
constexpr gpg::REnumValue ResourceType[]={
    TOKEN(ESKIRMISHRES_Defense),
    TOKEN(ESKIRMISHRES_LandUnits),
    TOKEN(ESKIRMISHRES_AirUnits),
    TOKEN(ESKIRMISHRES_NavalUnits),
    TOKEN(ESKIRMISHRES_Expansion),
    TOKEN(ESKIRMISHRES_Artillery),
    TOKEN(ESKIRMISHRES_Experimentals),
    TOKEN(ESKIRMISHRES_Misc),
    TOKEN(ESKIRMISHRES_Slush),
    TOKEN(ESKIRMISHRES_All)
};

// 0x9312c0
constexpr gpg::REnumValue EventType[]={
    TOKEN(ESKIRMISHEVENT_UnitConstructed),
    TOKEN(ESKIRMISHEVENT_UnitDestroyed),
    TOKEN(ESKIRMISHEVENT_ResearchUnlocked),
    TOKEN(ESKIRMISHEVENT_BaseDestroyed),
    TOKEN(ESKIRMISHEVENT_BaseMassExtractorsFull),
    TOKEN(ESKIRMISHEVENT_StrategicThreatGreaterThan),
    TOKEN(ESKIRMISHEVENT_StrategicThreatLessThan),
    TOKEN(ESKIRMISHEVENT_BaseUnableToExpand),
    TOKEN(ESKIRMISHEVENT_EnemyUnitSighting),
    TOKEN(ESKIRMISHEVENT_EnemyDamageTaken),
    TOKEN(ESKIRMISHEVENT_EconomyStorageGreaterThan)
};

// 0x931830
constexpr gpg::REnumValue EventRepeatType[]={
    TOKEN(ESKIRMISHEVENTREPEAT_Callback),
    TOKEN(ESKIRMISHEVENTREPEAT_RepeatTest),
    TOKEN(ESKIRMISHEVENTREPEAT_TrueOnceRepeatTest)
};

// 0x931aa0
constexpr gpg::REnumValue ResponseType[]={
    TOKEN(ESKIRMISHRESPONSE_ChangeSpending),
    TOKEN(ESKIRMISHRESPONSE_StartResourceExpansionBase),
    TOKEN(ESKIRMISHRESPONSE_SetFlag),
    TOKEN(ESKIRMISHRESPONSE_ClearResourceExpansionBase),
    TOKEN(ESKIRMISHRESPONSE_HalfBakeExperimental),
    TOKEN(ESKIRMISHRESPONSE_ResearchNeed)
};

// 0x931e30
constexpr gpg::REnumValue ResponseScope[]={
    TOKEN(ESKIRMISHRESPONSESCOPE_Strategic),
    TOKEN(ESKIRMISHRESPONSESCOPE_Base),
    // The original string carries the response prefix here.
    {ESKIRMISHRESPONSESCOPE_SetFlag,"ESKIRMISHRESPONSE_SetFlag"}
};

// 0x9320a0
constexpr gpg::REnumValue PlatoonTaskType[]={
    TOKEN(ESKIRMISHPLATOONTASK_Hunt),
    TOKEN(ESKIRMISHPLATOONTASK_NavalHunt),
    TOKEN(ESKIRMISHPLATOONTASK_LandAttack),
    TOKEN(ESKIRMISHPLATOONTASK_LandGuardExpansion),
    TOKEN(ESKIRMISHPLATOONTASK_AirAttack),
    TOKEN(ESKIRMISHPLATOONTASK_NavalAttack),
    TOKEN(ESKIRMISHPLATOONTASK_TransportAttack),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerBuild),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerPatrol),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerRepairUnfinished),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerExpansionBase),
    TOKEN(ESKIRMISHPLATOONTASK_Wait),
    TOKEN(ESKIRMISHPLATOONTASK_Artillery),
    TOKEN(ESKIRMISHPLATOONTASK_ShieldMelter),
    TOKEN(ESKIRMISHPLATOONTASK_TML),
    TOKEN(ESKIRMISHPLATOONTASK_Nuke),
    TOKEN(ESKIRMISHPLATOONTASK_AntiNuke),
    TOKEN(ESKIRMISHPLATOONTASK_Commander),
    TOKEN(ESKIRMISHPLATOONTASK_CommanderHead),
    TOKEN(ESKIRMISHPLATOONTASK_AirScout),
    TOKEN(ESKIRMISHPLATOONTASK_LandScout),
    TOKEN(ESKIRMISHPLATOONTASK_NeuralLandAttack),
    TOKEN(ESKIRMISHPLATOONTASK_NeuralAirAttack),
    TOKEN(ESKIRMISHPLATOONTASK_NeuralBomberAttack),
    TOKEN(ESKIRMISHPLATOONTASK_NeuralNavalAttack),
    TOKEN(ESKIRMISHPLATOONTASK_NUCAttack),
    TOKEN(ESKIRMISHPLATOONTASK_LandGuardBase),
    TOKEN(ESKIRMISHPLATOONTASK_AirGuardBase),
    TOKEN(ESKIRMISHPLATOONTASK_NavalGuardBase),
    TOKEN(ESKIRMISHPLATOONTASK_RogueNanite),
    TOKEN(ESKIRMISHPLATOONTASK_UnitMagnet),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerReclaim),
    TOKEN(ESKIRMISHPLATOONTASK_EngineerAssist),
    TOKEN(ESKIRMISHPLATOONTASK_MassFab),
    TOKEN(ESKIRMISHPLATOONTASK_Aegis),
    TOKEN(ESKIRMISHPLATOONTASK_Illuminator),
    TOKEN(ESKIRMISHPLATOONTASK_FactoryBuild),
    TOKEN(ESKIRMISHPLATOONTASK_TeleporterReset)
};

// 0x933360
constexpr gpg::REnumValue OperatorType[]={
    TOKEN(ESKIRMISHOPERATOR_GreaterThan),
    TOKEN(ESKIRMISHOPERATOR_LessThan)
};

// 0x933570
constexpr gpg::REnumValue DistressType[]={
    TOKEN(ESKIRMISHDISTRESSTYPE_Surface),
    TOKEN(ESKIRMISHDISTRESSTYPE_Air)
};

// 0x933780
constexpr gpg::REnumValue ThreatCheckType[]={
    TOKEN(ESKIRMISHTHREATCHECKTYPE_Destination),
    TOKEN(ESKIRMISHTHREATCHECKTYPE_Route)
};

// 0x933990
constexpr gpg::REnumValue TargPref[]={
    TOKEN(ESKIRMISHTARGPREF_Strongest),
    TOKEN(ESKIRMISHTARGPREF_Weakest)
};

#undef TOKEN
} // namespace

std::string SkirmishTaskName(ESkirmishPlatoonTaskType task) {
    static_assert(sizeof(PlatoonTaskType)/sizeof(PlatoonTaskType[0])==38);
    if (unsigned(task)>=38) return "UnknownTask";
    // This one switch arm includes a space absent in the type registry.
    if (task==ESKIRMISHPLATOONTASK_EngineerPatrol) return "EngineerPatrol ";
    return PlatoonTaskType[unsigned(task)].mName+sizeof("ESKIRMISHPLATOONTASK_")-1;
}

void SKIRMISH_RegisterEnums() {
    using detail::RegisterSerializedEnum;
    RegisterSerializedEnum<ESkirmishConditionType>("ESkirmishConditionType",".?AW4ESkirmishConditionType@Moho@@",
        "SKIRMISHCONDITION_",ConditionType);
    RegisterSerializedEnum<ESkirmishBuildRelativeType>("ESkirmishBuildRelativeType",".?AW4ESkirmishBuildRelativeType@Moho@@",
        "SKIRMISHBUILDREL_",BuildRelativeType);
    RegisterSerializedEnum<ESkirmishBuildLocationType>("ESkirmishBuildLocationType",".?AW4ESkirmishBuildLocationType@Moho@@",
        "SKIRMISHBUILDLOC_",BuildLocationType);
    RegisterSerializedEnum<ESkirmishResourceType>("ESkirmishResourceType",".?AW4ESkirmishResourceType@Moho@@",
        "ESKIRMISHRES_",ResourceType);
    RegisterSerializedEnum<ESkirmishEventType>("ESkirmishEventType",".?AW4ESkirmishEventType@Moho@@",
        "ESKIRMISHEVENT_",EventType);
    RegisterSerializedEnum<ESKirmishEventRepeatType>("ESKirmishEventRepeatType",".?AW4ESKirmishEventRepeatType@Moho@@",
        "ESKIRMISHEVENTREPEAT_",EventRepeatType);
    RegisterSerializedEnum<ESkirmishResponseType>("ESkirmishResponseType",".?AW4ESkirmishResponseType@Moho@@",
        "ESKIRMISHRESPONSE_",ResponseType);
    RegisterSerializedEnum<ESkirmishResponseScope>("ESkirmishResponseScope",".?AW4ESkirmishResponseScope@Moho@@",
        "ESKIRMISHRESPONSESCOPE_",ResponseScope);
    RegisterSerializedEnum<ESkirmishPlatoonTaskType>("ESkirmishPlatoonTaskType",".?AW4ESkirmishPlatoonTaskType@Moho@@",
        "ESKIRMISHPLATOONTASK_",PlatoonTaskType);
    RegisterSerializedEnum<ESkirmishOperatorType>("ESkirmishOperatorType",".?AW4ESkirmishOperatorType@Moho@@",
        "ESKIRMISHOPERATOR_",OperatorType);
    RegisterSerializedEnum<ESkirmishDistressType>("ESkirmishDistressType",".?AW4ESkirmishDistressType@Moho@@",
        "ESKIRMISHDISTRESSTYPE_",DistressType);
    RegisterSerializedEnum<ESkirmishThreatCheckType>("ESkirmishThreatCheckType",".?AW4ESkirmishThreatCheckType@Moho@@",
        "ESKIRMISHTHREATCHECKTYPE_",ThreatCheckType);
    RegisterSerializedEnum<ESkirmishTargPref>("ESkirmishTargPref",".?AW4ESkirmishTargPref@Moho@@",
        "ESKIRMISHTARGPREF_",TargPref);
}

} // namespace Moho
