#pragma once
#include "LeaderboardCatalog.h"
#include <memory>

struct GSMGameData;
struct GSMPlayerData;
namespace Moho {
struct GSMPlayerScore;
struct GSMScoreServices;

class LeaderboardScores {
public:
    struct Services {
        std::function<bool()> enabled;
        std::function<float(unsigned)> rankedRating;
        std::function<float()> waitSeconds;
        std::function<void(const char*)> log;
    };
    // The profile and catalog are kept by the session's provider.
    LeaderboardScores(LeaderboardCatalog&,Services);
    void Ranked(const GSMPlayerScore&,unsigned index=101);                    // 0xb0a010
    bool CheckReady();                                                        // 0xb09880
    void Submit(const GSMPlayerData&,const GSMGameData&,const GSMPlayerScore&); // 0xb098a0
    static void Bind(GSMScoreServices&,std::weak_ptr<LeaderboardScores>);

private:
    using Table=LeaderboardCatalog::Table;
    void Message(const char*) const;
    void Participation(const GSMGameData&,const GSMPlayerData&);              // 0xb09b80
    void Factions(const GSMGameData&,const GSMPlayerData&);                   // 0xb09c50
    void Map(const GSMGameData&);                                             // 0xb09ed0
    void Outcome(Table&,const GSMPlayerScore&);                               // 0xb0a280
    void ScoreTime(Table&,const GSMPlayerScore&);                             // 0xb0a450
    void Counters(Table&,const GSMPlayerScore&);                              // 0xb0a600
    LeaderboardCatalog& mCatalog;
    Services mServices;
};
} // namespace Moho
