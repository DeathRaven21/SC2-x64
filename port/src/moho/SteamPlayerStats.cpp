#include "SteamPlayerStats.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
namespace {
using Kind=SteamPlayerStats::Kind;
// The provider's index is used by the match accounting code.
// Keep the original ordering, including the two distinct 1v1 rating keys.
constexpr SteamPlayerStats::Catalog defaults{{                                 // 0x15206d8
    {"STAT_Camp_NumGames",Kind::Integer},
    {"STAT_Camp_NumWins",Kind::Integer},
    {"STAT_Camp_NumLosses",Kind::Integer},
    {"STAT_Camp_Score",Kind::Integer},
    {"STAT_Camp_UnitsBuilt",Kind::Integer},
    {"STAT_Camp_ExperimentalsBuilt",Kind::Integer},
    {"STAT_Camp_UnitsKilled",Kind::Integer},
    {"STAT_Camp_EnemiesKilled",Kind::Integer},
    {"STAT_Camp_EnemiesExperimentalsDestroyed",Kind::Integer},
    {"STAT_Camp_EnemiesCommandersDestroyed",Kind::Integer},
    {"STAT_Camp_UnitsDamageDealt",Kind::Integer},
    {"STAT_Camp_UnitsDamageReceive",Kind::Integer},
    {"STAT_Camp_ProducedMass",Kind::Integer},
    {"STAT_Camp_ConsumedMass",Kind::Integer},
    {"STAT_Camp_ReclaimedMass",Kind::Integer},
    {"STAT_Camp_ProducedEnergy",Kind::Integer},
    {"STAT_Camp_ConsumedEnergy",Kind::Integer},
    {"STAT_Camp_ProducedResearch",Kind::Integer},
    {"STAT_Camp_IncomeResearch",Kind::Integer},
    {"STAT_Camp_UnitsUnlocked",Kind::Integer},
    {"STAT_Camp_LearnedCount",Kind::Integer},
    {"STAT_Camp_ExperienceEarned",Kind::Integer},
    {"STAT_Camp_AverageScore",Kind::Average},
    {"STAT_Camp_AverageUnitsBuilt",Kind::Average},
    {"STAT_Camp_AverageExperimentalsBuilt",Kind::Average},
    {"STAT_Camp_AverageUnitsKilled",Kind::Average},
    {"STAT_Camp_AverageEnemiesKilled",Kind::Average},
    {"STAT_Camp_AverageEnemiesExperimentalsDestroyed",Kind::Average},
    {"STAT_Camp_AverageEnemiesCommandersDestroyed",Kind::Average},
    {"STAT_Camp_AverageUnitsDamageDealt",Kind::Average},
    {"STAT_Camp_AverageUnitsDamageReceive",Kind::Average},
    {"STAT_Camp_AverageProducedMass",Kind::Average},
    {"STAT_Camp_AverageConsumedMass",Kind::Average},
    {"STAT_Camp_AverageReclaimedMass",Kind::Average},
    {"STAT_Camp_AverageProducedEnergy",Kind::Average},
    {"STAT_Camp_AverageConsumedEnergy",Kind::Average},
    {"STAT_Camp_AverageProducedResearch",Kind::Average},
    {"STAT_Camp_AverageIncomeResearch",Kind::Average},
    {"STAT_Camp_AverageUnitsUnlocked",Kind::Average},
    {"STAT_Camp_AverageLearnedCount",Kind::Average},
    {"STAT_Camp_AverageExperienceEarned",Kind::Average},
    {"STAT_Score",Kind::Integer},
    {"STAT_UnitsBuilt",Kind::Integer},
    {"STAT_ExperimentalsBuilt",Kind::Integer},
    {"STAT_UnitsKilled",Kind::Integer},
    {"STAT_EnemiesKilled",Kind::Integer},
    {"STAT_EnemiesExperimentalsDestroyed",Kind::Integer},
    {"STAT_EnemiesCommandersDestroyed",Kind::Integer},
    {"STAT_UnitsDamageDealt",Kind::Integer},
    {"STAT_UnitsDamageReceive",Kind::Integer},
    {"STAT_ProducedMass",Kind::Integer},
    {"STAT_ConsumedMass",Kind::Integer},
    {"STAT_ReclaimedMass",Kind::Integer},
    {"STAT_ProducedEnergy",Kind::Integer},
    {"STAT_ConsumedEnergy",Kind::Integer},
    {"STAT_ProducedResearch",Kind::Integer},
    {"STAT_IncomeResearch",Kind::Integer},
    {"STAT_UnitsUnlocked",Kind::Integer},
    {"STAT_LearnedCount",Kind::Integer},
    {"STAT_ExperienceEarned",Kind::Integer},
    {"STAT_AverageScore",Kind::Average},
    {"STAT_AverageUnitsBuilt",Kind::Average},
    {"STAT_AverageExperimentalsBuilt",Kind::Average},
    {"STAT_AverageUnitsKilled",Kind::Average},
    {"STAT_AverageEnemiesKilled",Kind::Average},
    {"STAT_AverageEnemiesExperimentalsDestroyed",Kind::Average},
    {"STAT_AverageEnemiesCommandersDestroyed",Kind::Average},
    {"STAT_AverageUnitsDamageDealt",Kind::Average},
    {"STAT_AverageUnitsDamageReceive",Kind::Average},
    {"STAT_AverageProducedMass",Kind::Average},
    {"STAT_AverageConsumedMass",Kind::Average},
    {"STAT_AverageReclaimedMass",Kind::Average},
    {"STAT_AverageProducedEnergy",Kind::Average},
    {"STAT_AverageConsumedEnergy",Kind::Average},
    {"STAT_AverageProducedResearch",Kind::Average},
    {"STAT_AverageIncomeResearch",Kind::Average},
    {"STAT_AverageUnitsUnlocked",Kind::Average},
    {"STAT_AverageLearnedCount",Kind::Average},
    {"STAT_AverageExperienceEarned",Kind::Average},
    {"STAT_SP_Plays",Kind::Integer},
    {"STAT_MPCS_Plays",Kind::Integer},
    {"STAT_MP_Plays",Kind::Integer},
    {"STAT_MP_Wins",Kind::Integer},
    {"STAT_MP_Losses",Kind::Integer},
    {"STAT_MP_WinRatio",Kind::Float},
    {"STAT_MPAss_Plays",Kind::Integer},
    {"STAT_MPAss_Wins",Kind::Integer},
    {"STAT_MPAss_Losses",Kind::Integer},
    {"STAT_MPAss_WinRatio",Kind::Float},
    {"STAT_MPSup_Plays",Kind::Integer},
    {"STAT_MPSup_Wins",Kind::Integer},
    {"STAT_MPSup_Losses",Kind::Integer},
    {"STAT_MPSup_WinRatio",Kind::Float},
    {"STAT_1v1_Plays",Kind::Integer},
    {"STAT_1v1_Wins",Kind::Integer},
    {"STAT_1v1_Losses",Kind::Integer},
    {"STAT_1v1_WinRatio",Kind::Float},
    {"STAT_1v1Ass_Plays",Kind::Integer},
    {"STAT_1v1Ass_Wins",Kind::Integer},
    {"STAT_1v1Ass_Losses",Kind::Integer},
    {"STAT_1v1Ass_WinRatio",Kind::Float},
    {"STAT_1v1Ass_s2_Rating",Kind::Float},
    {"STAT_1v1Sup_Plays",Kind::Integer},
    {"STAT_1v1Sup_Wins",Kind::Integer},
    {"STAT_1v1Sup_Losses",Kind::Integer},
    {"STAT_1v1Sup_WinRatio",Kind::Float},
    {"STAT_1v1Sup_Rating",Kind::Float},
    {"STAT_FFA_Plays",Kind::Integer},
    {"STAT_FFA_Wins",Kind::Integer},
    {"STAT_FFA_Losses",Kind::Integer},
    {"STAT_FFA_WinRatio",Kind::Float},
    {"STAT_FFAAss_Plays",Kind::Integer},
    {"STAT_FFAAss_Wins",Kind::Integer},
    {"STAT_FFAAss_Losses",Kind::Integer},
    {"STAT_FFAAss_WinRatio",Kind::Float},
    {"STAT_FFASup_Plays",Kind::Integer},
    {"STAT_FFASup_Wins",Kind::Integer},
    {"STAT_FFASup_Losses",Kind::Integer},
    {"STAT_FFASup_WinRatio",Kind::Float},
    {"STAT_Team_Plays",Kind::Integer},
    {"STAT_Team_Wins",Kind::Integer},
    {"STAT_Team_Losses",Kind::Integer},
    {"STAT_Team_WinRatio",Kind::Float},
    {"STAT_TeamAss_Plays",Kind::Integer},
    {"STAT_TeamAss_Wins",Kind::Integer},
    {"STAT_TeamAss_Losses",Kind::Integer},
    {"STAT_TeamAss_WinRatio",Kind::Float},
    {"STAT_TeamSup_Plays",Kind::Integer},
    {"STAT_TeamSup_Wins",Kind::Integer},
    {"STAT_TeamSup_Losses",Kind::Integer},
    {"STAT_TeamSup_WinRatio",Kind::Float},
    {"STAT_SP_UEFPlays",Kind::Integer},
    {"STAT_SP_CYBPlays",Kind::Integer},
    {"STAT_SP_ILLPlays",Kind::Integer},
    {"STAT_MPCS_UEFPlays",Kind::Integer},
    {"STAT_MPCS_CYBPlays",Kind::Integer},
    {"STAT_MPCS_ILLPlays",Kind::Integer},
    {"STAT_MP_UEFPlays",Kind::Integer},
    {"STAT_MP_CYBPlays",Kind::Integer},
    {"STAT_MP_ILLPlays",Kind::Integer},
    {"STAT_MPAss_UEFPlays",Kind::Integer},
    {"STAT_MPAss_CYBPlays",Kind::Integer},
    {"STAT_MPAss_ILLPlays",Kind::Integer},
    {"STAT_MPSup_UEFPlays",Kind::Integer},
    {"STAT_MPSup_CYBPlays",Kind::Integer},
    {"STAT_MPSup_ILLPlays",Kind::Integer},
    {"STAT_1v1_UEFPlays",Kind::Integer},
    {"STAT_1v1_CYBPlays",Kind::Integer},
    {"STAT_1v1_ILLPlays",Kind::Integer},
    {"STAT_1v1Ass_UEFPlays",Kind::Integer},
    {"STAT_1v1Ass_CYBPlays",Kind::Integer},
    {"STAT_1v1Ass_ILLPlays",Kind::Integer},
    {"STAT_1v1Sup_UEFPlays",Kind::Integer},
    {"STAT_1v1Sup_CYBPlays",Kind::Integer},
    {"STAT_1v1Sup_ILLPlays",Kind::Integer},
    {"STAT_FFA_UEFPlays",Kind::Integer},
    {"STAT_FFA_CYBPlays",Kind::Integer},
    {"STAT_FFA_ILLPlays",Kind::Integer},
    {"STAT_FFAAss_UEFPlays",Kind::Integer},
    {"STAT_FFAAss_CYBPlays",Kind::Integer},
    {"STAT_FFAAss_ILLPlays",Kind::Integer},
    {"STAT_FFASup_UEFPlays",Kind::Integer},
    {"STAT_FFASup_CYBPlays",Kind::Integer},
    {"STAT_FFASup_ILLPlays",Kind::Integer},
    {"STAT_Team_UEFPlays",Kind::Integer},
    {"STAT_Team_CYBPlays",Kind::Integer},
    {"STAT_Team_ILLPlays",Kind::Integer},
    {"STAT_TeamAss_UEFPlays",Kind::Integer},
    {"STAT_TeamAss_CYBPlays",Kind::Integer},
    {"STAT_TeamAss_ILLPlays",Kind::Integer},
    {"STAT_TeamSup_UEFPlays",Kind::Integer},
    {"STAT_TeamSup_CYBPlays",Kind::Integer},
    {"STAT_TeamSup_ILLPlays",Kind::Integer},
    {"STAT_LastRankedGameStarted",Kind::Integer},
    {"STAT_LastRankedGameFinished",Kind::Integer},
    {"STAT_LastOpponentRating",Kind::Float},
    {"STAT_LastRankedLadder",Kind::Integer},
    {"STAT_LastRankedGameValue",Kind::Integer},
    {"STAT_GenericEloRating",Kind::Float},
    {"STAT_RankedDisconnect",Kind::Integer},
    {"STAT_RankedValidEnding",Kind::Integer},
}};
static_assert(defaults.back().name!=nullptr);
}

SteamPlayerStats::SteamPlayerStats(SteamProfileServices host)
    :mHost(std::move(host)),mEntries(defaults),
     mReceived(SteamProfileCallback::Received,mHost.watch,[this](const void* p,bool) {
         SteamStatsResult event(p);
         OnReceived(event.game,event.result);
     }),
     mStored(SteamProfileCallback::Stored,mHost.watch,[this](const void* p,bool) {
         SteamStatsResult event(p);
         OnStored(event.game,event.result);
     }) {
    mGame=mHost.appId?mHost.appId():0;
    Request();
}

bool SteamPlayerStats::Request() {
    mReady=false;
    if (!mHost.CanRequest()) return false;
    for (auto& e:mEntries) {
        if (e.kind==Kind::Integer) e.integer=0;
        else {
            if (e.kind==Kind::Average) e.count=e.seconds=0;
            e.number=0;
        }
    }
    auto user=mHost.currentUser();
    mReceived.Set(mHost.request(user));
    return true;
}

bool SteamPlayerStats::Store() {
    if (!mHost.enabled || !mHost.enabled()) return false;
    if (!mReady) {
        gpg::LOG_Printf("Unable to Store Stats because the stats system is not initialized");
        return false;
    }
    for (auto& e:mEntries) {
        switch (e.kind) {
        case Kind::Integer:
            if (mHost.writeInteger) mHost.writeInteger(e.name,e.integer);
            break;
        case Kind::Float:
            if (mHost.writeFloat) mHost.writeFloat(e.name,e.number);
            break;
        case Kind::Average:
            if (mHost.updateAverage) mHost.updateAverage(e.name,e.count,double(e.seconds));
            if (mHost.readFloat) mHost.readFloat(e.name,e.number);
            break;
        }
    }
    return mHost.store && mHost.store();
}

void SteamPlayerStats::OnReceived(Id game,int result) {
    if (game!=mGame) return;
    if (result!=1) {
        gpg::LOG_Printf("RequestStats - failed, %d\n",result);
        return;
    }
    gpg::LOG_Printf("Received stats and achievements from Steam\n");
    for (auto& e:mEntries) {
        if (e.kind==Kind::Integer) {
            if (mHost.readInteger && mHost.readInteger(e.name,e.integer))
                gpg::LOG_Printf("Stat %s [%d]",e.name,e.integer);
            else gpg::LOG_Printf("Problem trying to read %s",e.name);
        } else {
            if (mHost.readFloat && mHost.readFloat(e.name,e.number))
                gpg::LOG_Printf("Stat %s [%f]",e.name,double(e.number));
            else gpg::LOG_Printf("Problem trying to read %s",e.name);
        }
    }
    gpg::LOG_Printf("Finished Retrieving Stats");
    mReady=true;
}

void SteamPlayerStats::OnStored(Id game,int result) {
    if (game!=mGame) return;
    if (result==1) {
        gpg::LOG_Printf("StoreStats - success\n");
    } else if (result==8) {
        gpg::LOG_Printf("StoreStats - some failed to validate\n");
        OnReceived(game,1);
    } else {
        gpg::LOG_Printf("StoreStats - failed, %d\n",result);
        Request();
    }
}

// The original getters accept indices 0..180. The two increment helpers
// also admit 181, past the end of the catalog. Do not address another
// object's storage for an invalid index.
void SteamPlayerStats::AddFloat(unsigned index,float value) {
    if (mReady && index<Count) mEntries[index].number+=value;
}
void SteamPlayerStats::AddInteger(unsigned index,int value) {
    if (mReady && index<Count) {
        auto& counter=mEntries[index].integer;
        counter=static_cast<int>(static_cast<unsigned>(counter)+static_cast<unsigned>(value));
    }
}
void SteamPlayerStats::AddAverage(unsigned index,float count,float seconds) {
    if (mReady && index<Count) {
        mEntries[index].seconds+=seconds;
        mEntries[index].count+=count;
    }
}
void SteamPlayerStats::SetFloat(unsigned index,float value) {
    if (mReady && index<Count) mEntries[index].number=value;
}
void SteamPlayerStats::SetInteger(unsigned index,int value) {
    if (mReady && index<Count) mEntries[index].integer=value;
}
void SteamPlayerStats::SetAverage(unsigned index,float count) {
    if (mReady && index<Count) {
        mEntries[index].count=count;
        mEntries[index].seconds=1;
    }
}
float SteamPlayerStats::Float(unsigned index) const {
    return mReady && index<Count?mEntries[index].number:0;
}
int SteamPlayerStats::Integer(unsigned index) const {
    return mReady && index<Count?mEntries[index].integer:0;
}
} // namespace Moho
