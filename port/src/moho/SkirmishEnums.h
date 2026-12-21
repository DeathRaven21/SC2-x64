#pragma once
#include <string>

namespace Moho {

enum ESkirmishConditionType : int {
    SKIRMISHCONDITION_MassGreaterThanOrEqual=0,
    SKIRMISHCONDITION_MassLessThan=1,
    SKIRMISHCONDITION_EnergyGreaterThanOrEqual=2,
    SKIRMISHCONDITION_EnergyLessThan=3,
    SKIRMISHCONDITION_CanAffordUnit=4,
    SKIRMISHCONDITION_NotCloseToAffordingUnit=5,
    SKIRMISHCONDITION_ReclaimableMassAroundBase=6,
    SKIRMISHCONDITION_MassStorageTypeGreaterThan=7,
    SKIRMISHCONDITION_EnergyStorageTypeGreaterThan=8,
    SKIRMISHCONDITION_MassStorageTypeLessThan=9,
    SKIRMISHCONDITION_EnergyStorageTypeLessThan=10,
    SKIRMISHCONDITION_UnitCapRatioGreaterThanOrEqual=11,
    SKIRMISHCONDITION_UnitCapRatioLessThan=12,
    SKIRMISHCONDITION_BaseStructuresMassValueGreaterThanOrEqual=13,
    SKIRMISHCONDITION_CategoryGreaterThanOrEqual=14,
    SKIRMISHCONDITION_CategoryLessThan=15,
    SKIRMISHCONDITION_BaseFactoriesGreaterThanOrEqual=16,
    SKIRMISHCONDITION_BaseFactoriesLessThan=17,
    SKIRMISHCONDITION_BaseFactoriesRatioGreaterThanOrEqual=18,
    SKIRMISHCONDITION_TargetBrainCategoryGreaterThanOrEqual=19,
    SKIRMISHCONDITION_TargetBrainCategoryLessThan=20,
    SKIRMISHCONDITION_UnfinishedStructuresAroundBase=21,
    SKIRMISHCONDITION_BaseEnemyUnitsInRangeGreaterThan=22,
    SKIRMISHCONDITION_BaseIsNaval=23,
    SKIRMISHCONDITION_BaseCanAffordUnit=24,
    SKIRMISHCONDITION_BaseUnitIdGreaterThanOrEqual=25,
    SKIRMISHCONDITION_BaseUnitIdLessThan=26,
    SKIRMISHCONDITION_BaseEngineerCountGreaterThan=27,
    SKIRMISHCONDITION_BaseEngineerCountLessThan=28,
    SKIRMISHCONDITION_BaseNeedsEngineer=29,
    SKIRMISHCONDITION_BaseNeedsEngineerBuilt=30,
    SKIRMISHCONDITION_BaseFriendlyUnitsNearbyGreaterThan=31,
    SKIRMISHCONDITION_BaseFriendlyUnitsNearbyLessThan=32,
    SKIRMISHCONDITION_BasePoolUnitsLessThan=33,
    SKIRMISHCONDITION_BasePoolUnitsGreaterThan=34,
    SKIRMISHCONDITION_BasePoolUnitRatioLessThan=35,
    SKIRMISHCONDITION_BaseNeedsMassExtractor=36,
    SKIRMISHCONDITION_BaseNeedsExpansionEngineer=37,
    SKIRMISHCONDITION_BaseNeedsDefenses=38,
    SKIRMISHCONDITION_BaseThreatGreaterThan=39,
    SKIRMISHCONDITION_BaseThreatLessThan=40,
    SKIRMISHCONDITION_TargetBrainThreatGreaterThan=41,
    SKIRMISHCONDITION_TargetBrainThreatLessThan=42,
    SKIRMISHCONDITION_UnitFactionCheck=43,
    SKIRMISHCONDITION_UnitBuildCheck=44,
    SKIRMISHCONDITION_FactoryCanBuildUpgradeModule=45,
    SKIRMISHCONDITION_BuilderIsNotInCategory=46,
    SKIRMISHCONDITION_EngineerBlueprintCanAfford=47,
    SKIRMISHCONDITION_EngineerBlueprintPositionQuery=48,
    SKIRMISHCONDITION_EngineerBlueprintDefensiveQuery=49,
    SKIRMISHCONDITION_AllBasesMassBuilt=50,
    SKIRMISHCONDITION_TestFlag=51,
    SKIRMISHCONDITION_NeedScouting=52,
    SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainMass=53,
    SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainEnergy=54,
    SKIRMISHCONDITION_LessEnergyIncomeThanDrain=55,
    SKIRMISHCONDITION_LessMassIncomeThanDrain=56,
    SKIRMISHCONDITION_IsSkirmishLandMap=57,
    SKIRMISHCONDITION_NotSkirmishLandMap=58,
    SKIRMISHCONDITION_IsSkirmishAmphibiousMap=59,
    SKIRMISHCONDITION_NotSkirmishAmphibiousMap=60,
    SKIRMISHCONDITION_ResearchRequired=61,
    SKIRMISHCONDITION_FogOfWarEnabled=62,
    SKIRMISHCONDITION_NeedRadar=63,
    SKIRMISHCONDITION_HasResearch=64,
    SKIRMISHCONDITION_NoRushTimeLessThan=66,
    SKIRMISHCONDITION_NoRushTimeGreaterThanOrEqual=67,
    SKIRMISHCONDITION_DifficultyLevelEqualTo=65
};

enum ESkirmishBuildRelativeType : int {
    SKIRMISHBUILDREL_Closest=0,
    SKIRMISHBUILDREL_CenterPoint=1,
    SKIRMISHBUILDREL_None=2
};

enum ESkirmishBuildLocationType : int {
    SKIRMISHBUILDLOC_Engineer=0,
    SKIRMISHBUILDLOC_Base=1,
    SKIRMISHBUILDLOC_DefensivePoint=2,
    SKIRMISHBUILDLOC_MassPoint=3,
    SKIRMISHBUILDLOC_NavalMarker=4
};

enum ESkirmishResourceType : int {
    ESKIRMISHRES_Defense=0,
    ESKIRMISHRES_LandUnits=1,
    ESKIRMISHRES_AirUnits=2,
    ESKIRMISHRES_NavalUnits=3,
    ESKIRMISHRES_Expansion=4,
    ESKIRMISHRES_Artillery=5,
    ESKIRMISHRES_Experimentals=6,
    ESKIRMISHRES_Misc=7,
    ESKIRMISHRES_Slush=8,
    ESKIRMISHRES_All=9
};

enum ESkirmishEventType : int {
    ESKIRMISHEVENT_UnitConstructed=0,
    ESKIRMISHEVENT_UnitDestroyed=1,
    ESKIRMISHEVENT_ResearchUnlocked=2,
    ESKIRMISHEVENT_BaseDestroyed=3,
    ESKIRMISHEVENT_BaseMassExtractorsFull=4,
    ESKIRMISHEVENT_StrategicThreatGreaterThan=5,
    ESKIRMISHEVENT_StrategicThreatLessThan=6,
    ESKIRMISHEVENT_BaseUnableToExpand=7,
    ESKIRMISHEVENT_EnemyUnitSighting=8,
    ESKIRMISHEVENT_EnemyDamageTaken=9,
    ESKIRMISHEVENT_EconomyStorageGreaterThan=10
};

enum ESKirmishEventRepeatType : int {
    ESKIRMISHEVENTREPEAT_Callback=0,
    ESKIRMISHEVENTREPEAT_RepeatTest=1,
    ESKIRMISHEVENTREPEAT_TrueOnceRepeatTest=2
};

enum ESkirmishResponseType : int {
    ESKIRMISHRESPONSE_ChangeSpending=0,
    ESKIRMISHRESPONSE_StartResourceExpansionBase=1,
    ESKIRMISHRESPONSE_SetFlag=2,
    ESKIRMISHRESPONSE_ClearResourceExpansionBase=3,
    ESKIRMISHRESPONSE_HalfBakeExperimental=4,
    ESKIRMISHRESPONSE_ResearchNeed=5
};

enum ESkirmishResponseScope : int {
    ESKIRMISHRESPONSESCOPE_Strategic=0,
    ESKIRMISHRESPONSESCOPE_Base=1,
    ESKIRMISHRESPONSESCOPE_SetFlag=2
};

enum ESkirmishPlatoonTaskType : int {
    ESKIRMISHPLATOONTASK_Hunt=0,
    ESKIRMISHPLATOONTASK_NavalHunt=1,
    ESKIRMISHPLATOONTASK_LandAttack=2,
    ESKIRMISHPLATOONTASK_LandGuardExpansion=3,
    ESKIRMISHPLATOONTASK_AirAttack=4,
    ESKIRMISHPLATOONTASK_NavalAttack=5,
    ESKIRMISHPLATOONTASK_TransportAttack=6,
    ESKIRMISHPLATOONTASK_EngineerBuild=7,
    ESKIRMISHPLATOONTASK_EngineerPatrol=8,
    ESKIRMISHPLATOONTASK_EngineerRepairUnfinished=9,
    ESKIRMISHPLATOONTASK_EngineerExpansionBase=10,
    ESKIRMISHPLATOONTASK_Wait=11,
    ESKIRMISHPLATOONTASK_Artillery=12,
    ESKIRMISHPLATOONTASK_ShieldMelter=13,
    ESKIRMISHPLATOONTASK_TML=14,
    ESKIRMISHPLATOONTASK_Nuke=15,
    ESKIRMISHPLATOONTASK_AntiNuke=16,
    ESKIRMISHPLATOONTASK_Commander=17,
    ESKIRMISHPLATOONTASK_CommanderHead=18,
    ESKIRMISHPLATOONTASK_AirScout=19,
    ESKIRMISHPLATOONTASK_LandScout=20,
    ESKIRMISHPLATOONTASK_NeuralLandAttack=21,
    ESKIRMISHPLATOONTASK_NeuralAirAttack=22,
    ESKIRMISHPLATOONTASK_NeuralBomberAttack=23,
    ESKIRMISHPLATOONTASK_NeuralNavalAttack=24,
    ESKIRMISHPLATOONTASK_NUCAttack=25,
    ESKIRMISHPLATOONTASK_LandGuardBase=26,
    ESKIRMISHPLATOONTASK_AirGuardBase=27,
    ESKIRMISHPLATOONTASK_NavalGuardBase=28,
    ESKIRMISHPLATOONTASK_RogueNanite=29,
    ESKIRMISHPLATOONTASK_UnitMagnet=30,
    ESKIRMISHPLATOONTASK_EngineerReclaim=31,
    ESKIRMISHPLATOONTASK_EngineerAssist=32,
    ESKIRMISHPLATOONTASK_MassFab=33,
    ESKIRMISHPLATOONTASK_Aegis=34,
    ESKIRMISHPLATOONTASK_Illuminator=35,
    ESKIRMISHPLATOONTASK_FactoryBuild=36,
    ESKIRMISHPLATOONTASK_TeleporterReset=37
};

enum ESkirmishOperatorType : int {
    ESKIRMISHOPERATOR_GreaterThan=0,
    ESKIRMISHOPERATOR_LessThan=1
};

enum ESkirmishDistressType : int {
    ESKIRMISHDISTRESSTYPE_Surface=0,
    ESKIRMISHDISTRESSTYPE_Air=1
};

enum ESkirmishThreatCheckType : int {
    ESKIRMISHTHREATCHECKTYPE_Destination=0,
    ESKIRMISHTHREATCHECKTYPE_Route=1
};

enum ESkirmishTargPref : int {
    ESKIRMISHTARGPREF_Strongest=0,
    ESKIRMISHTARGPREF_Weakest=1
};

std::string SkirmishTaskName(ESkirmishPlatoonTaskType);                        // 0x932f70
void SKIRMISH_RegisterEnums();
} // namespace Moho
