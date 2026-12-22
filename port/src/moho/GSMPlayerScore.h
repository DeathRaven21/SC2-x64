#pragma once
#include "ArmyScore.h"
#include <cstdint>
#include <set>

struct GSMPlayerData;
namespace Moho {
class IArmy;

// A report holds the player's platform and session IDs separately.
// The simulation provides the float counters as an army-indexed map.
struct GSMPlayerScore {
    GSMPlayerScore()=default;                                                 // 0xad45b0
    GSMPlayerScore(const GSMPlayerData&,const IArmy&,ArmyScore&);              // 0xad7870
    std::uint64_t user=0;
    float totalScore=0;                                                        // +0x08
    float timePlayed=0;                                                        // +0x0c
    float unitsBuilt=0;                                                        // +0x10
    float experimentalsBuilt=0;                                                // +0x14
    float unitsKilled=0;                                                       // +0x18
    float enemiesKilled=0;                                                     // +0x1c
    float experimentalsDestroyed=0;                                            // +0x20
    float commandersDestroyed=0;                                               // +0x24
    float damageDealt=0;                                                       // +0x28
    float damageReceived=0;                                                    // +0x2c
    float massProduced=0;                                                      // +0x30
    float massConsumed=0;                                                      // +0x34
    float massReclaimed=0;                                                     // +0x38
    float energyProduced=0;                                                    // +0x3c
    float energyConsumed=0;                                                    // +0x40
    float researchProduced=0;                                                  // +0x44
    float researchIncome=0;                                                    // +0x48
    float unitsUnlocked=0;                                                     // +0x4c
    float researchLearned=0;                                                   // +0x50
    float experienceEarned=0;                                                  // +0x54
    unsigned player=0;                                                       // +0x58
    bool survived=false;                                                      // +0x5c
    int team=-1;                                                              // +0x60
    float weight=1.f;                                                         // +0x64
};

struct GSMScoreOrder {
    bool operator()(const GSMPlayerScore& a,const GSMPlayerScore& b) const {
        return a.totalScore<b.totalScore;
    }
};
using GSMPlayerScores=std::multiset<GSMPlayerScore,GSMScoreOrder>;
GSMPlayerScores::iterator InsertScore(GSMPlayerScores&,const GSMPlayerScore&); // 0xadce20
} // namespace Moho
