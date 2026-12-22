#pragma once
#include <memory>
#include <mutex>

struct GSMGameData;
struct GSMPlayerData;
namespace Moho {
struct GSMPlayerScore;
struct GSMScoreServices;
class SteamPlayerStats;

struct SteamRatingReport {
    float before=0,after=0,opponentBefore=0,opponentAfter=0;
    bool won=false,disconnected=false;
};

class SteamMatchStats {
public:
    explicit SteamMatchStats(std::shared_ptr<SteamPlayerStats>);
    void Sync(const GSMGameData&,const GSMPlayerData&,GSMPlayerScore&);        // 0xb04fb0
    bool Rating(unsigned state,SteamRatingReport&) const;                       // 0xb05130
    static void Bind(GSMScoreServices&,std::weak_ptr<SteamMatchStats>);
private:
    void Classify(const GSMGameData&,const GSMPlayerData&,bool won);          // 0xb04c10
    void Ranked(const GSMGameData&,const GSMPlayerData&,bool won);            // 0xb05630
    std::shared_ptr<SteamPlayerStats> mProfile;
    mutable std::recursive_mutex mMutex;
    SteamRatingReport mRating;
    bool mHasRating=false;
};
} // namespace Moho
