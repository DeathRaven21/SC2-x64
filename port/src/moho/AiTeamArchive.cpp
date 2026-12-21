#include "AiTeamArchive.h"
#include "AiSkirmishEvent.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "SkirmishEnums.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Team=AiSkirmishTeamManager;
using TeamDistressPointEval=Team::Alert;
using EnemyPick=Team::Target;

template<class Archive> void AlertFields(Archive* a,void* p,int version,RRef*) { // 0x97abb0, 0x97ac70
    if (version<=0) return;
    auto& alert=*static_cast<TeamDistressPointEval*>(p);
    int army=int(alert.army);
    Value(*a,army);
    Field(*a,alert.position);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        alert.army=unsigned(army);
        a->ReadUInt(&alert.expiry);
    } else a->WriteUInt(alert.expiry);
    Value(*a,alert.priority);
    Value(*a,alert.magnitude);
    auto type=ESkirmishDistressType(alert.air);
    Field(*a,type);
    if constexpr (std::is_same_v<Archive,ReadArchive>) alert.air=unsigned(type);
}

template<class Archive> void TeamFields(Archive* a,void* p,int version,RRef*) { // 0x97ad40, 0x97ade0
    if (version<=0) return;
    auto& team=*static_cast<Team*>(p);
    Field(*a,team.mArmies);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        a->ReadUInt(&team.mLeader);
        a->ReadUInt(&team.mTarget);
    } else {
        a->WriteUInt(team.mLeader);
        a->WriteUInt(team.mTarget);
    }
    // The working EnemyPick list survives an in-place read. A newly
    // constructed team will rebuild it the next time it selects an enemy.
    Field(*a,team.mAlerts);
}
} // namespace

void STRATEGY_RegisterTeams() {
    MATH_RegisterReflection();
    SKIRMISH_RegisterEnums();
    RTYPE_RegisterVector<unsigned>(".?AV?$vector@IV?$allocator@I@std@@@std@@"); // 0x94b8b0
    static BlueprintType<EnemyPick> pick("EnemyPick",".?AUEnemyPick@Moho@@",nullptr);
    static BlueprintType<TeamDistressPointEval> alert("TeamDistressPointEval",
        ".?AUTeamDistressPointEval@Moho@@",[](auto& t){t.mVersion=1;});
    static SerSaveLoadHelper<TeamDistressPointEval> fields(AlertFields<ReadArchive>,AlertFields<WriteArchive>);
    RTYPE_RegisterVector<EnemyPick>(                                         // 0x979e20
        ".?AV?$vector@UEnemyPick@Moho@@V?$allocator@UEnemyPick@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<TeamDistressPointEval>(                             // 0x979e90
        ".?AV?$vector@UTeamDistressPointEval@Moho@@V?$allocator@UTeamDistressPointEval@Moho@@@std@@@std@@");
    static BlueprintType<Team> manager("AiSkirmishTeamManager",".?AVAiSkirmishTeamManager@Moho@@",
        [](auto& t){ t.Defaults(); t.mVersion=1; });                          // 0x977b00
    static SerSaveLoadHelper<Team> contents(TeamFields<ReadArchive>,TeamFields<WriteArchive>);
}
} // namespace Moho
