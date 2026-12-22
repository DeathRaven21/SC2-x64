#include "GSMPlayerScore.h"
#include "ArmyVariableData.h"
#include "GSMPlayerData.h"
#include <stdexcept>

namespace Moho {
GSMPlayerScore::GSMPlayerScore(const GSMPlayerData& p,const IArmy& army,ArmyScore& values) {
    user=std::uint64_t(p.mId);
    player=p.mUnknown10;
    team=p.mUnknown24==-1?int(player+10u):p.mUnknown24;
    survived=!army.mVariable.mUnknown160;
    // Missing statistics are inserted as zeroes into the supplied map.
    totalScore=values["TotalScore"];
    timePlayed=values["Time_Played"];
    unitsBuilt=values["Units_History"];
    experimentalsBuilt=values["Units_Experimentals_Built"];
    unitsKilled=values["Units_Killed"];
    enemiesKilled=values["Enemies_Killed"];
    experimentalsDestroyed=values["Enemies_Experimentals_Destroyed"];
    commandersDestroyed=values["Enemies_Commanders_Destroyed"];
    damageDealt=values["Units_TotalDamageDealt"];
    damageReceived=values["Units_TotalDamageReceive"];
    massProduced=values["Economy_TotalProduced_Mass"];
    massConsumed=values["Economy_TotalConsumed_Mass"];
    massReclaimed=values["Economy_Reclaimed_Mass"];
    energyProduced=values["Economy_TotalProduced_Energy"];
    energyConsumed=values["Economy_TotalConsumed_Energy"];
    researchProduced=values["Economy_TotalProduced_Research"];
    researchIncome=values["Economy_Income_Research"];
    unitsUnlocked=values["Economy_Research_Units_Unlocked"];
    researchLearned=values["Economy_Research_Learned_Count"];
    // The original reads consumed energy a second time here.
    energyConsumed=values["Economy_TotalConsumed_Energy"];
    experienceEarned=values["Experience_Earned"];
}

GSMPlayerScores::iterator InsertScore(GSMPlayerScores& scores,const GSMPlayerScore& score) {
    if (scores.size()>0x2762760u) throw std::length_error("map/set<T> too long");
    return scores.insert(score);
}
} // namespace Moho
