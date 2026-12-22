#pragma once
#include "simcommand_fixture.h"
#include <algorithm>

namespace ui {
using simcon::Output;
using simcon::Number;
using simcon::Check;
using simcon::U;
static constexpr const char* names[]={
    "AI_RunOpponentAI",
    "AI_DebugArmyIndex",
    "AI_RenderDebugAttackVectors",
    "AI_RenderDebugPlayableRect",
    "AI_DebugPathGraphs",
    "AI_DebugPathGraphs_Type",
    "AI_DebugCollision",
    "AI_DebugPlatoons",
    "AI_DebugIgnorePlayableRect",
    "gpnav_DebugPaths",
    "gpnav_FailDumps",
    "ReconFlush",
    "ai_InstaBuild",
    "ai_FreeBuild",
    "NeedRefuelThresholdRatio",
    "NeedRepairThresholdRatio",
    "DumpSCAInfo",
    "SallyShears",
    "KoreProfileStart",
    "KoreProfileStop",
    "BlingBling",
    "AddResearchPoints",
    "ZeroExtraStorage",
    "DamageUnit",
    "AddImpulse",
    "ForrestsCane",
    "CreatePlatoon",
    "CreateSkirmishBase",
    "AddEngineer",
    "AI_PrintResourceManagerData",
    "SetVeterancyLevel",
    "DumpNetData",
    "gpnav_ShowCostField",
    "gpnav_ShowFlowField",
    "gpnav_ShowAgentIds",
    "gpnav_ShowHGrid",
    "gpnav_ShowPathWork",
    "gpnav_ShowGroups",
    "dbg",
    "AddBeam",
    "efx_NewEmitter",
    "efx_AttachEmitter",
    "AddLightParticle",
    "NoDamage",
    "Purge",
    "tree_AccelFactor",
    "tree_SpringFactor",
    "tree_DampFactor",
    "tree_UprootFactor",
    "sim_Gravity",
    "sim_WaterDensity",
    "sim_AirDensity",
    "ShowRaisedPlatforms",
    "ShowUnitSnapToGround",
    "ren_ShowAnimTreeState",
    "KillAll",
    "DestroyAll",
    "RandomElevationOffset",
    "AirLookAheadMult",
    "ShowAirHeight",
    "DebugSetConsumptionActive",
    "DebugSetConsumptionInActive",
    "DebugSetProductionActive",
    "DebugSetProductionInActive",
    "DebugAIStatesOn",
    "DebugAIStatesOff",
    "dbg_BombDropZone",
    "path_ArmyBudget",
    "SetArmyColor",
    "CompleteAllResearch",
    "imap_debug",
    "imap_debug_grid",
    "imap_debug_grid_type",
    "imap_debug_grid_army",
    "gpnav_Stats",
    "gpnav_Save",
    "FlagUnitPlatoon",
    "sim_TestVarBool",
    "sim_TestVar",
    "sim_TestVarUByte",
    "sim_TestVarFloat",
    "sim_TestVarStr",
    "sim_TestFunc",
    "SimLog",
    "SimWarn",
    "SimError",
    "SimAssert",
    "SimCrash",
    "path_BackgroundUpdate",
    "path_BackgroundBudget",
    "sim_ChecksumPeriod",
    "sim_SyncLogCount",
    "sim_DebugCrash",
    "SimLua",
    "DebugSetPlayableRect",
    "DebugDumpArmyStats",
    "DebugMoveCamera",
    "TrackStats",
    "DumpUnits",
    "EnableQuickResearch",
    "AI_NeuralCutoffAir",
    "AI_NeuralRethinkTimeAir",
    "AI_AnnounceNeuralAirWeights",
    "AI_NeuralFriendMultAir",
    "AI_NeuralCutoff",
    "AI_AnnounceNeuralWeights",
    "AI_NeuralRethinkTime",
    "AI_NeuralUseRandom",
    "AI_NeuralFriendMult",
    "AI_NeuralCutoffNaval",
    "AI_NeuralRethinkTimeNaval",
    "AI_AnnounceNeuralNavalWeights",
    "AI_NeuralFriendMultNaval",
    "ai_debug_expansion",
    "ai_debug_attackpaths",
    "AI_NeuralNetDebug",
    "ai_debug_econ",
    "ai_debug_recon",
    "ai_debug_enemypicker",
    "ai_debug_distress",
    "SetUnitScaleMod",
    "IncUnitScale",
    "DecUnitScale",
    "DoSimCommand"
};
static constexpr const char* translate="LOC=function(x) return 'ui '..x end";
inline int64_t ticks;
inline unsigned signals;
struct Test {
    simcmd::Input input;
    std::string command;
    bool session=true,expired=false;
    int64_t epoch=0,pending=0;
    unsigned beat;
    Test(unsigned i) : input(i),beat(i*2654435761u) {
        ticks=0x240000000LL+i*57;
        signals=0;
        if (i%4==2) pending=0x200000000LL;
        epoch=ticks-123-i;
        if (i%19==0) epoch=ticks;
        if (i%23==0) epoch=ticks+5;
        command=names[i%(sizeof names/sizeof *names-1)];
        if (i%2) for (auto& c:command) if (c>='A' && c<='Z') c+=32;
        static const char* args[]={"","  true"," toggLE","  -7"," += 2",
            " \"two words\" \"quote;a\" "," -0.000005; sim_TestVar 2048"," \"\""};
        command+=args[(i/3)%8];
        if (i%13==0) command=std::string("DoSimCommand ")+input.text.c_str()+"; "+command;
        if (i%17==0) command="DoSimCommand";
        session=i%29!=0;
        expired=session && i%17!=0 && i%5==1;
        input.ids.resize(std::min<size_t>(input.ids.size(),15));
    }
};
template<class Driver> int Cases(unsigned n) {
    Driver driver;
    for (auto* name:names) driver.Describe(name);
    std::puts("");
    for (unsigned i=0;i<n;++i) {
        driver.Run(Test(i));
        Number(signals);
        std::puts("");
    }
    return 0;
}
} // namespace ui
