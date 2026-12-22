#include "ArmyStatsDump.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "SimArmy.h"
#include "Sim.h"
#include "UnitBlueprint.h"
#include "gpg/FileStream.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include "gpg/TextIO.h"
#include <limits>
#include <utility>

std::string PLAT_PickArmyStatsDirectory();

namespace Moho {
namespace {
ArmyStatsDirectoryPicker pick;
std::string directory;                                                        // 0x15291f4
unsigned nextSnapshot;                                                         // 0x18ca510
int Count(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
}

void Breakdown(gpg::TextWriter& file,RRuleGameRules& rules,CArmyStatItem& item,bool enemies) {
    // The retail debug command makes a private copy before logging. Log
    // callbacks can update the statistics while the report is in progress.
    auto values=item.mByBlueprint;                                           // 0x821820
    for (auto [bp,value]:values) {
        if (!bp) continue;
        auto* id=bp->mBlueprintId.c_str();
        auto* name=bp->mDescription.c_str();
        int count=Count(value);
        gpg::LOG_Printf(enemies ? " %s(%s): %d":"%s(%s): %d",id,name,count);
        file.Printf("%s(%s), %d\n",id,name,count);
    }
    file.WriteNewline();
    // Preserve the two concatenated category names in the shipping table.
    for (const char* key:{"AIR","LAND","NAVAL","ENGINEER","ARTILLERY","ANTIAIR",
            "RADARSHIELDTRANSPORTATION","STRUCTURE","FACTORY","AIRSTAGINGPLATFORM","NUKE",
            "ANTIMISSILEENERGYPRODUCTION","MASSPRODUCTION","DEFENSE","TECH1","TECH2","TECH3"}) {
        int count=Count(item.GetBlueprintStat(rules.LookupCategory(key)));
        gpg::LOG_Printf(enemies ? "%s : %d":"%s: %d",key,count);
        file.Printf("%s, %d\n",key,count);
    }
}
} // namespace

void SIM_SetArmyStatsDirectoryPicker(ArmyStatsDirectoryPicker picker) {
    pick=std::move(picker);
    directory.clear();
}

void DumpArmyStats(CArmyStats& stats) {
    auto* brain=stats.Owner();
    if (!brain || !brain->mArmy || !brain->mSim || !brain->mSim->mRules) return;
    if (directory.empty()) directory=pick ? pick():PLAT_PickArmyStatsDirectory();
    if (directory.empty()) return;
    auto& rules=*brain->mSim->mRules;
    auto index=int(brain->mArmy->mConstant.mIndex);
    auto name=gpg::STR_Printf("%s/SnapShot%d.txt",directory.c_str(),int(nextSnapshot++));
    gpg::FileStream stream(name.c_str(),gpg::Stream::ModeSend,0);
    gpg::TextWriter file(&stream);
    gpg::LOG_Printf("********** DUMPING ARMY BUILT SUMMARY FOR ARMY (%d) **********",index);
    auto& active=*stats.CachedInt("Units_Active");
    auto& history=*stats.CachedInt("Units_History");
    auto& lost=*stats.CachedInt("Units_Killed");
    gpg::LOG_Printf(" Units Produced/Active/Killed: %i/%i/%i",StatInteger(history),StatInteger(active),StatInteger(lost));
    file.Printf("Units Active, %d\n",StatInteger(active));
    file.Printf("Units Produced, %d\n",StatInteger(history));
    file.Printf("Units Killed, %d\n\n",StatInteger(lost));
    Breakdown(file,rules,history,false);
    file.WriteNewline();
    gpg::LOG_Printf("********** DUMPING ECONOMY STATS FOR ARMY (%d) **********",index);
    for (const char* path:{"Economy_TotalProduced_Energy","Economy_TotalConsumed_Energy","Economy_Income_Energy",
            "Economy_Output_Energy","Economy_Stored_Energy","Economy_Reclaimed_Energy","Economy_MaxStorage_Energy",
            "Economy_PeakStorage_Energy","Economy_TotalProduced_Mass","Economy_TotalConsumed_Mass","Economy_Income_Mass",
            "Economy_Output_Mass","Economy_Stored_Mass","Economy_Reclaimed_Mass","Economy_MaxStorage_Mass",
            "Economy_PeakStorage_Mass"}) {
        auto* item=stats.Find(path);
        float value=item ? StatFloat(*item):0.f;
        gpg::LOG_Printf("%s: %.2f",path,value);
        file.Printf("%s, %.2f\n",path,value);
    }
    file.WriteNewline();
    gpg::LOG_Printf("********** DUMPING ENEMY KILLED SUMMARY FOR ARMY (%d) **********",index);
    auto& kills=*stats.CachedInt("Enemies_Killed");
    gpg::LOG_Printf(" Enemies Killed: %i",StatInteger(kills));
    file.Printf("Enemies Killed, %d\n\n",StatInteger(kills));
    Breakdown(file,rules,kills,true);
    gpg::LOG_Printf("***************************************************************");
    stream.VirtClose(gpg::Stream::ModeBoth);
}
} // namespace Moho
