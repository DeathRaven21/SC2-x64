#include "SteamMatchStats.h"
#include "GSMGameData.h"
#include "GSMScoreServices.h"
#include "SteamPlayerStats.h"
#include "SteamRating.h"
#include "gpg/ByteString.h"
#include "gpg/Log.h"
#include <algorithm>
#include <climits>
#include <map>
#include <set>
#include <utility>

namespace Moho {
namespace {
int AsCounter(float x) {
    // CVTTSS2SI returns the indefinite integer for out-of-range inputs.
    return x>=-2147483648.f && x<2147483648.f ? static_cast<int>(x) : INT_MIN;
}

void Counters(SteamPlayerStats& stats,const GSMPlayerScore& s,bool campaign) {
    // Neither list contains time played. Each average receives the original
    // float sample with a duration of one, including on repeated reports.
    const float sample[]{
        s.totalScore,s.unitsBuilt,s.experimentalsBuilt,s.unitsKilled,s.enemiesKilled,
        s.experimentalsDestroyed,s.commandersDestroyed,s.damageDealt,s.damageReceived,
        s.massProduced,s.massConsumed,s.massReclaimed,s.energyProduced,s.energyConsumed,
        s.researchProduced,s.researchIncome,s.unitsUnlocked,s.researchLearned,s.experienceEarned
    };
    unsigned total=campaign?3:41;
    unsigned average=campaign?22:60;
    if (campaign) {                                                            // 0xb040f0
        stats.AddInteger(0,1);
        stats.AddInteger(s.survived?1:2,1);
    }
    for (float v:sample) {                                                     // 0xb045d0
        stats.AddInteger(total++,AsCounter(v));
        stats.SetAverage(average++,v);
    }
}

void Result(SteamPlayerStats& stats,unsigned index,bool won) {                 // 0xb04a80
    stats.AddInteger(index,1);
    stats.AddInteger(index+(won?1:2),1);
    // The original divides the integer counts before converting to float.
    const int plays=std::max(1,stats.Integer(index));
    stats.SetFloat(index+3,static_cast<float>(stats.Integer(index+1)/plays));
}

void Faction(SteamPlayerStats& stats,unsigned base,const GSMPlayerData& player) {
    stats.AddInteger(base+player.mUnknown29,1);                               // 0xb04ba0
}

float Floor(float x) { return x>1000.f?x:1000.f; }
void Rounds(float& a,float& b,bool won,unsigned count) {
    for (unsigned i=0;i<count;++i) AdjustSteamRatings(a,b,won);
}

void GenericRating(SteamPlayerStats& stats,const GSMGameData& game,
                   const GSMPlayerData& local,bool won) {                    // 0xb052d0
    std::map<int,SteamRatingMean> teams;
    const SteamRatingMean* own=nullptr;
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        const int key=p.mUnknown24<0?static_cast<int>(p.mUnknown10+100):p.mUnknown24;
        auto& team=teams[key];
        team.Add(Floor(p.mUnknown0C));
        if (p.mUnknown10==local.mUnknown10) own=&team;
    }
    if (!own) {
        gpg::LOG_Printf("We don't seem to be in the roster anywhere. Failure in UpdateGenericRating");
        return;
    }
    SteamRatingMean change;
    for (const auto& entry:teams) {
        if (&entry.second==own) continue;
        float a=Floor(own->value),b=Floor(entry.second.value);
        Rounds(a,b,won,game.mUnknownC0);
        change.Add(a-own->value);
    }
    stats.SetFloat(178,Floor(own->value+change.value));
}
} // namespace

SteamMatchStats::SteamMatchStats(std::shared_ptr<SteamPlayerStats> profile)
    :mProfile(std::move(profile)) {}

void SteamMatchStats::Ranked(const GSMGameData& game,const GSMPlayerData& local,bool won) {
    const auto other=game.mPlayers.find(local.mUnknown10==game.mUnknown40?1:0);
    if (other==game.mPlayers.end()) return;
    float a=Floor(local.mUnknown0C),b=Floor(other->second.mUnknown0C);
    mRating={a,a,b,b,won,game.mUnknown1B6};
    Rounds(mRating.after,mRating.opponentAfter,won,game.mUnknownC0);
    mProfile->SetFloat(101,Floor(mRating.after));
    mHasRating=true;
}

void SteamMatchStats::Classify(const GSMGameData& game,const GSMPlayerData& local,bool won) {
    auto& stats=*mProfile;
    if (!game.mUnknownD1) {
        stats.AddInteger(79,1);
        Faction(stats,131,local);
        return;
    }
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        if (!p.mUnknown2A && !p.mUnknown2B) {
            stats.AddInteger(80,1);
            Faction(stats,134,local);
            return;
        }
    }

    std::set<int> seen;
    bool repeated=false;
    for (const auto& item:game.mPlayers) {
        const int team=item.second.mUnknown24;
        if (team!=-1 && !seen.insert(team).second) {
            repeated=true;
            break;
        }
    }
    GenericRating(stats,game,local,won);
    auto record=[&](unsigned index,unsigned faction) {
        Result(stats,index,won);
        Faction(stats,faction,local);
    };
    record(81,137);
    // The key strings for the repeated-team branch say FFA in the catalog.
    if (game.mUnknown1A5) record(93,146);
    else if (repeated) record(107,155);
    else record(119,164);

    if (gpg::ByteString::StartsWithNoCase(game.mVictory.c_str(),"demoralization")) {
        record(85,140);
        if (game.mUnknown1A5) {
            Ranked(game,local,won);
            record(97,149);
        } else if (repeated) record(111,158);
        else record(123,167);
    } else if (gpg::ByteString::StartsWithNoCase(game.mVictory.c_str(),"domination")) {
        if (repeated) record(115,161);
        else record(127,170);
    }
}

void SteamMatchStats::Sync(const GSMGameData& game,const GSMPlayerData& local,GSMPlayerScore& score) {
    std::lock_guard lock(mMutex);
    if (!mProfile) return;
    auto& stats=*mProfile;
    if (game.mUnknown1A5) {
        stats.SetInteger(174,1);
        if (game.mUnknown1B6) {
            stats.AddInteger(179,1);
            const float valid=std::max(20.f,static_cast<float>(stats.Integer(180)));
            if (static_cast<float>(stats.Integer(179))/valid>0.1f) score.survived=false;
        } else stats.AddInteger(180,1);
    }
    if (game.mUnknownDD || game.mUnknownD1) Counters(stats,score,game.mUnknownDD);
    if (!game.mUnknownDD) Classify(game,local,score.survived);
    stats.Store();
}

bool SteamMatchStats::Rating(unsigned state,SteamRatingReport& report) const {
    std::lock_guard lock(mMutex);
    if (state!=2 || !mHasRating) return false;
    report=mRating;
    return true;
}

void SteamMatchStats::Bind(GSMScoreServices& services,std::weak_ptr<SteamMatchStats> owner) {
    services.syncPlayer=[owner](const GSMGameData& game,const GSMPlayerScore& score) {
        if (auto self=owner.lock()) {
            auto it=std::find_if(game.mPlayers.begin(),game.mPlayers.end(),[&](const auto& p) {
                return p.second.mUnknown10==score.player;
            });
            if (it==game.mPlayers.end()) return;
            auto copy=score;
            self->Sync(game,it->second,copy);
        }
    };
}
} // namespace Moho
