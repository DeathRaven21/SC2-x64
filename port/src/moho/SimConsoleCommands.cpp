#include "SimConsoleCommands.h"
#include "Localization.h"

namespace Moho {
namespace {
struct Alias { const char *name,*help; };
constexpr Alias aliases[]={
    {"AI_RunOpponentAI","Turns on or off Opponent AI"}, // 0x106c590
    {"AI_DebugArmyIndex","Set up a army index for debugging purposes"}, // 0x106c610
    {"AI_RenderDebugAttackVectors","Toggle on/off rendering of debug base attack vectors"}, // 0x106c690
    {"AI_RenderDebugPlayableRect","Toggle on/off rendering of debug playable rect"}, // 0x106c710
    {"AI_DebugPathGraphs","Toggle on/off rendering of path graphs"}, // 0x106c790
    {"AI_DebugPathGraphs_Type","Set the type of path graph to display"}, // 0x106c810
    {"AI_DebugCollision","Toggle on/off collision detection"}, // 0x106c890
    {"AI_DebugPlatoons","Toggle on/off platoon debugging"}, // 0x106c910
    {"AI_DebugIgnorePlayableRect","Toggle on/off ignore playable rect"}, // 0x106c990
    {"gpnav_DebugPaths","Toggle gpnav debugging on/off."}, // 0x106dd20
    {"gpnav_FailDumps","Toggle gpnav fail dump on/off."}, // 0x106dda0
    {"ReconFlush","Flush all recon databases (destroys all blips)"}, // 0x106f450
    {"ai_InstaBuild","Units build instantly."}, // 0x1070ce0
    {"ai_FreeBuild","Unit build costs are 0"}, // 0x1070d60
    {"NeedRefuelThresholdRatio","Start looking for refueling platform when fuel ratio drops below this point"}, // 0x1074ab0
    {"NeedRepairThresholdRatio","Start looking for refueling platform when health ratio drops below this point"}, // 0x1074b30
    {"DumpSCAInfo","DumpSCAInfo(animName)"}, // 0x1075a10
    {"SallyShears","Reveal entire map."}, // 0x10765d0
    {"KoreProfileStart","Go faster stripes. Start Kore script profiler."}, // 0x1076640
    {"KoreProfileStop","Stop Kore script profiler. The results are dumped to a csv file in DEVKIT root."}, // 0x10766b0
    {"BlingBling","Cash money yo"}, // 0x1076720
    {"AddResearchPoints","Adds research points to the focus army's economy."}, // 0x1076790
    {"ZeroExtraStorage","Set energy and mass extra storage to 0"}, // 0x1076800
    {"DamageUnit","Damage the selected unit (negative values heal)"}, // 0x1076870
    {"AddImpulse","AddImpulse (x,y,z)"}, // 0x10768e0
    {"ForrestsCane","Add the buff ForrestsCane to the selected units"}, // 0x1076950
    {"CreatePlatoon","CreatePlatoon <taskName>"}, // 0x10769c0
    {"CreateSkirmishBase","CreateSkirmishBase <baseName> <x> <z>"}, // 0x1076a30
    {"AddEngineer","AddEngineer <baseName>"}, // 0x1076aa0
    {"AI_PrintResourceManagerData","AI_PrintResourceManagerData"}, // 0x1076b10
    {"SetVeterancyLevel","Sets the veterancy level of the unit"}, // 0x1076b80
    {"DumpNetData","Dumps neural net data"}, // 0x1076bf0
    {"gpnav_ShowCostField","Toggle gpnav wall debugging on/off."}, // 0x1076c90
    {"gpnav_ShowFlowField","Toggle gpnav flow field debugging on/off."}, // 0x1076d10
    {"gpnav_ShowAgentIds","Toggle gpnav agent ids on/off."}, // 0x1076d90
    {"gpnav_ShowHGrid","Toggle gpnav hgrid debugging on/off."}, // 0x1076e10
    {"gpnav_ShowPathWork","Toggle gpnav path work debugging on/off."}, // 0x1076e90
    {"gpnav_ShowGroups","Toggle gpnav group debugging on/off."}, // 0x1076f10
    {"dbg","Enable/Disable debug overlay"}, // 0x1077090
    {"AddBeam","Add a test beam into the world"}, // 0x1077240
    {"efx_NewEmitter","Create an emitter, must specify blueprint"}, // 0x10774f0
    {"efx_AttachEmitter","Attach an emitter to selected unit, must specify bone name and blueprint"}, // 0x1077560
    {"AddLightParticle","Add a light to the world under the cursor"}, // 0x10777b0
    {"NoDamage","Disables all damage to units when set."}, // 0x1078020
    {"Purge","Purge all entities of a specified type <shield|projectile|unit|all>.  If any optional army indices are supplied, destroy those army's entities."}, // 0x1078320
    {"tree_AccelFactor","How quickly falling trees accelerate"}, // 0x1078c20
    {"tree_SpringFactor","How quickly swaying trees spring back"}, // 0x1078ca0
    {"tree_DampFactor","Damping on swaying trees (0 to 1)"}, // 0x1078d20
    {"tree_UprootFactor","How far to raise falling trees up out of the ground"}, // 0x1078da0
    {"sim_Gravity","Show or change the current gravity.  Units are ogrids/(second^2)"}, // 0x1079160
    {"sim_WaterDensity","Show or change the current water density.  Units are tons/m^3"}, // 0x10791e0
    {"sim_AirDensity","Show or change the current air density.  Units are tons/m^3"}, // 0x1079260
    {"ShowRaisedPlatforms","Turns on or off rendering of raised platform for tweaking and setting up purposes"}, // 0x1079cc0
    {"ShowUnitSnapToGround","Turns on or off rendering of rotated mobile unit footprint "}, // 0x1079d40
    {"ren_ShowAnimTreeState","Turns on or off debug rendering of current anim tree state"}, // 0x1079dc0
    {"KillAll","Kill all units"}, // 0x107a120
    {"DestroyAll","Destroy all units.  If any optional army indices are supplied, destroy those army's units."}, // 0x107a190
    {"RandomElevationOffset","Alter random non-combat elevation offset so plane don't all stick on the same plane"}, // 0x107a440
    {"AirLookAheadMult","Alter the air units look ahead distance"}, // 0x107aa10
    {"ShowAirHeight","show air height when flying on/off?"}, // 0x107aa90
    {"DebugSetConsumptionActive","debug function to turn selected units consumption of resources into active state"}, // 0x107bd60
    {"DebugSetConsumptionInActive","debug function to turn selected units consumption of resources into inactive state"}, // 0x107bdd0
    {"DebugSetProductionActive","debug function to turn selected units production of resources into active state"}, // 0x107be40
    {"DebugSetProductionInActive","debug function to turn selected units production of resources into inactive state"}, // 0x107beb0
    {"DebugAIStatesOn","debug function to show some AI states"}, // 0x107bf20
    {"DebugAIStatesOff","debug function to show some AI states"}, // 0x107bf90
    {"dbg_BombDropZone","Toggle on/off rendering of bomb drop zone"}, // 0x107c420
    {"path_ArmyBudget","Budget for each army to do pathfinding each tick"}, // 0x107d910
    {"SetArmyColor","SetArmyColor(army, primary color, secondary color)"}, // 0x107dcf0
    {"CompleteAllResearch","Completes all research to level 1"}, // 0x107de20
    {"imap_debug","Toggle influence map debug info."}, // 0x107e1e0
    {"imap_debug_grid","Toggle influence map debug grid info."}, // 0x107e260
    {"imap_debug_grid_type","Set influence map debug grid threat type."}, // 0x107e2e0
    {"imap_debug_grid_army","Set influence map debug grid for which army threat type."}, // 0x107e360
    {"gpnav_Stats","Toggle gpnav stats on/off."}, // 0x107e7a0
    {"gpnav_Save","Save gpnav state to disk"}, // 0x107eb20
    {"FlagUnitPlatoon","flags the specific unit's platoon for debug"}, // 0x107f140
    {"sim_TestVarBool","Test variable - not used."}, // 0x107f2c0
    {"sim_TestVar","Test variable - not used."}, // 0x107f340
    {"sim_TestVarUByte","Test variable - not used."}, // 0x107f3c0
    {"sim_TestVarFloat","Test variable - not used."}, // 0x107f440
    {"sim_TestVarStr","Test variable - not used."}, // 0x107f4c0
    {"sim_TestFunc","Test function - not used."}, // 0x107f530
    {"SimLog","Log a string (for debugging purposes)"}, // 0x107f5a0
    {"SimWarn","Log a warning string (for debugging purposes)"}, // 0x107f610
    {"SimError","Log an error string (for debugging purposes)"}, // 0x107f680
    {"SimAssert","Fail an assertion (for debugging purposes)"}, // 0x107f6f0
    {"SimCrash","Cause a crash (for debugging purposes)"}, // 0x107f760
    {"path_BackgroundUpdate","Update pathfinding tables in background"}, // 0x107fbd0
    {"path_BackgroundBudget","Maximum number of steps to run pathfinder in background"}, // 0x107fc50
    {"sim_ChecksumPeriod","How many beats between checksums."}, // 0x107fcd0
    {"sim_SyncLogCount","How many sync logs should we store on disk."}, // 0x107fd50
    {"sim_DebugCrash","Crash the sim."}, // 0x107fed0
    {"SimLua","Run some lua code in the sim's Lua."}, // 0x10800e0
    {"DebugSetPlayableRect","Set the playable rect of the map (minX, minZ, maxX, maxZ)."}, // 0x10803a0
    {"DebugDumpArmyStats","Dump current stats for army index."}, // 0x1080410
    {"DebugMoveCamera","Debug function for moving the camera in sim script."}, // 0x1080480
    {"TrackStats","Begin/End tracking stats of selected units."}, // 0x10805e0
    {"DumpUnits","Print out units in play"}, // 0x1080650
    {"EnableQuickResearch",""}, // 0x1081b50
    {"AI_NeuralCutoffAir","Value to cut and run"}, // 0x1082af0
    {"AI_NeuralRethinkTimeAir","Number of ticks to rethink"}, // 0x1082b70
    {"AI_AnnounceNeuralAirWeights","Log the neural choices or not"}, // 0x1082bf0
    {"AI_NeuralFriendMultAir","Friend unit data mult"}, // 0x1082c70
    {"AI_NeuralCutoff","The cutoff at which point the AI will run"}, // 0x1082d60
    {"AI_AnnounceNeuralWeights","Whether to announce the weights the AI has found"}, // 0x1082de0
    {"AI_NeuralRethinkTime","Number of ticks to rethink"}, // 0x1082e60
    {"AI_NeuralUseRandom","Use random weights"}, // 0x1082ee0
    {"AI_NeuralFriendMult","Friend unit data mult"}, // 0x1082f60
    {"AI_NeuralCutoffNaval","Value to cut and run"}, // 0x1083050
    {"AI_NeuralRethinkTimeNaval","Number of ticks to rethink"}, // 0x10830d0
    {"AI_AnnounceNeuralNavalWeights","Log the neural choices or not"}, // 0x1083150
    {"AI_NeuralFriendMultNaval","Friend unit data mult"}, // 0x10831d0
    {"ai_debug_expansion","Toggle AI expansion debug info."}, // 0x1085200
    {"ai_debug_attackpaths","Toggle AI attack path debug info."}, // 0x1085280
    {"AI_NeuralNetDebug","Toggle for debugging NN data"}, // 0x1085300
    {"ai_debug_econ","Toggle AI econ debug info."}, // 0x1085380
    {"ai_debug_recon","Toggle AI recon debug info."}, // 0x1085400
    {"ai_debug_enemypicker","Toggle AI enemy picker debug info."}, // 0x1085770
    {"ai_debug_distress","Toggle AI distress info."}, // 0x10857f0
    {"SetUnitScaleMod","Change the selected unit's scale for testing purposes."}, // 0x108ab90
    {"IncUnitScale","Change the selected unit's scale for testing purposes."}, // 0x108ac00
    {"DecUnitScale","Change the selected unit's scale for testing purposes."}, // 0x108ac70
};
} // namespace

SimConsoleCommands::SimConsoleCommands(Console& console)
    : mSubmit(console,"DoSimCommand","do a sim command.",
              [this](const ConsoleArgs& args){ Submit(args); }) {             // 0x108d3d0
    for (const auto& alias:aliases) {
        std::string target=std::string("DoSimCommand ")+alias.name;
        mAliases.push_back(std::make_unique<CConAlias>(
            console,alias.name,alias.help,target.c_str()));
    }
}

void SimConsoleCommands::Submit(const ConsoleArgs& args) {
    if (args.size()<=1) {
        ConsolePrint("usage: DoSimCommand command args...");
        return;
    }
    if (!context.session) {
        ConsolePrint("%s",LOC(context.lua,"<LOC _No_session>").c_str());
        return;
    }
    SimConsoleRequest command;
    auto& selected=context.selected;
    for (auto it=selected.begin();it!=selected.end();) {
        if (auto* entity=it->second.Get()) {
            command.selection.Add(entity->mId.value);
            ++it;
        } else {
            it=selected.erase(it);                                             // 0x74d300
        }
    }
    command.text=JoinConsoleArgs(ConsoleArgs(args.begin()+1,args.end()));
    command.position=context.cursor;
    command.army=context.army;
    context.session->DoSimCommand(command);
}
} // namespace Moho
