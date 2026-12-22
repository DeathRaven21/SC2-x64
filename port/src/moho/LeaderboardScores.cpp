#include "LeaderboardScores.h"
#include "LeaderboardKeys.h"
#include "GSMGameData.h"
#include "GSMScoreServices.h"
#include "gpg/ByteString.h"
#include "gpg/Log.h"
#include <algorithm>
#include <array>
#include <utility>

namespace Moho {
namespace {
using Table=LeaderboardCatalog::Table;
CLeaderboardHandle* Lookup(const Table& table,const char* key) {
    return LeaderboardCatalog::Find(table,key);
}

void Increment(const Table& table,const char* key) {
    if (auto* p=Lookup(table,key)) p->Increment();
}

int Score(long double number) {
    // The original switches the x87 control word to truncate, then uses
    // the low word of a signed 64-bit conversion, including on overflow.
    if (!(number>=-0x1p63L && number<0x1p63L)) return 0;
    return static_cast<int>(static_cast<std::int64_t>(number));
}

constexpr const char* incomplete="Could not write leaderboards because we failed to retrieve one or more boards";
bool Assassination(const GSMGameData& game) {
    return gpg::ByteString::StartsWithNoCase(game.mVictory.c_str(),"demoralization");
}
} // namespace

LeaderboardScores::LeaderboardScores(LeaderboardCatalog& catalog,Services services)
    :mCatalog(catalog),mServices(std::move(services)) {}

void LeaderboardScores::Message(const char* text) const {
    if (mServices.log) mServices.log(text);
    else gpg::LOG_Printf("%s",text);
}

bool LeaderboardScores::CheckReady() {
    if (mCatalog.RefreshReady()) return true;
    Message("Unable to write leaderboards because they have not been previously read.");
    return false;
}

void LeaderboardScores::Participation(const GSMGameData& game,const GSMPlayerData& local) {
    const auto& shared=mCatalog.tables[4];
    if (game.mUnknownC0>1) Increment(shared,board::Betting);
    auto* players=Lookup(shared,board::Players);
    auto* ai=Lookup(shared,board::AI);
    if (!players || !ai) return;
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        if (p.mUnknown10!=local.mUnknown10 && p.mUnknown2A && p.mUnknown24!=local.mUnknown24) {
            players->Increment();
            return;
        }
    }
    ai->Increment();
}

void LeaderboardScores::Factions(const GSMGameData& game,const GSMPlayerData& local) {
    static constexpr const char* plays[]{board::UEFPlays,board::CybranPlays,board::IllPlays};
    static constexpr const char* matchups[][3]{
        {nullptr,board::UEFvCybran,board::UEFvIll},
        {board::CybranvUEF,nullptr,board::CybranvIll},
        {board::IllvUEF,board::IllvCybran,nullptr}
    };
    const auto& shared=mCatalog.tables[4];
    const unsigned faction=local.mUnknown29;
    if (faction>=3) return;
    Increment(shared,plays[faction]);
    if (!game.mUnknownD1 || !game.mOptions.empty() || Assassination(game)) return;

    // This branch counts the final active faction in slot order. It does
    // not use the match's surviving player for the second index.
    unsigned count=0,last=0;
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        if (p.mUnknown2B) continue;
        if (!p.mUnknown2A) return;
        if (p.mUnknown14>=0) {
            ++count;
            last=p.mUnknown29;
        }
    }
    if (count==2 && last<3 && last!=faction) Increment(shared,matchups[faction][last]);
}

void LeaderboardScores::Map(const GSMGameData& game) {
    if (game.mUnknown1A5) return;
    // Map string addresses can differ between the game and the catalog.
    for (auto& row:mCatalog.tables[4]) {
        if (game.mUnknown48==row.first) {
            row.second->Increment();
            return;
        }
    }
}

void LeaderboardScores::Outcome(Table& table,const GSMPlayerScore& s) {
    auto* wins=Lookup(table,board::Wins);
    auto* losses=Lookup(table,board::Losses);
    if (!wins || !losses) {
        Message(incomplete);
        return;
    }
    unsigned won=wins->Entry().score,lost=losses->Entry().score;
    if (s.survived) {
        wins->Increment();
        ++won;
    } else {
        losses->Increment();
        ++lost;
    }
    const unsigned total=won+lost;
    if (total<10) return;
    const char* key=total>=1000?board::Ratio1000:total>=500?board::Ratio500:
                    total>=100?board::Ratio100:total>=25?board::Ratio25:board::Ratio10;
    if (auto* ratio=Lookup(table,key))
        ratio->Write(Score(static_cast<long double>(won)/static_cast<float>(total)*100));
}

void LeaderboardScores::ScoreTime(Table& table,const GSMPlayerScore& s) {
    auto* score=Lookup(table,board::TotalScore);
    auto* time=Lookup(table,board::TotalTime);
    auto* rate=Lookup(table,board::ScoreOverTime);
    if (!score || !time || !rate) {
        Message("Score over Time boards not found");
        return;
    }
    const float points=static_cast<float>(score->Entry().score)+s.totalScore;
    const float elapsed=static_cast<float>(time->Entry().score)+s.timePlayed;
    score->Write(Score(points));
    time->Write(Score(elapsed));
    rate->Write(Score(static_cast<long double>(points)/std::max(1.f,elapsed)));
}

void LeaderboardScores::Counters(Table& table,const GSMPlayerScore& s) {
    std::array<CLeaderboardHandle*,11> handles{};
    for (unsigned i=0;i<handles.size();++i) {
        handles[i]=Lookup(table,board::CounterKeys[i]);
        if (!handles[i]) {
            Message("Unable to write Stats leaderboards because some of the boards were not loaded");
            return;
        }
    }
    auto* games=handles.back();
    const float count=static_cast<float>(static_cast<int>(unsigned(games->Entry().score)+1u));
    const float scale=1.f/count;
    const float samples[]{s.unitsKilled,s.unitsBuilt,s.massProduced,s.energyProduced,s.researchProduced};
    std::array<float,10> results{};
    for (unsigned i=0;i<5;++i) {
        results[i]=static_cast<float>(handles[i]->Entry().score)+samples[i];
        // The game adds to the value downloaded for the average board itself.
        const float previous=static_cast<float>(handles[i+5]->Entry().score);
        results[i+5]=(previous+samples[i])*scale;
    }
    games->Increment();
    for (unsigned i=0;i<results.size();++i) handles[i]->Write(Score(results[i]));
}

void LeaderboardScores::Ranked(const GSMPlayerScore& s,unsigned index) {
    auto& table=mCatalog.tables[0];
    const float rating=mServices.rankedRating?mServices.rankedRating(index):0;
    auto* elo=Lookup(table,board::Elo);
    if (!elo) {
        Message("Could not write rating leaderboard because we failed to retrieve board");
        return;
    }
    elo->Write(Score(rating));
    auto* wait=Lookup(table,board::WaitTime);
    auto* games=Lookup(table,board::Games);
    if (!wait) {
        Message("Could not write rating ranked leaderboard because we failed to retrieve WAITTIME board");
        return;
    }
    if (!games) {
        Message("Could not write ranked leaderboards because we failed to retrieve one or more boards");
        return;
    }
    const long double count=std::max(1,games->Entry().score);
    const float elapsed=mServices.waitSeconds?mServices.waitSeconds():0;
    wait->Write(Score((wait->Entry().score*count+elapsed)/(count+1)));

    auto* wins=Lookup(table,board::RankedWins);
    auto* losses=Lookup(table,board::RankedLosses);
    if (!wins || !losses) {
        Message(incomplete);
        return;
    }
    (s.survived?wins:losses)->Increment();
    Increment(table,board::RankedGames);
    Outcome(table,s);
    Counters(table,s);
}

void LeaderboardScores::Submit(const GSMPlayerData& player,const GSMGameData& game,
                               const GSMPlayerScore& s) {
    if (!mServices.enabled || !mServices.enabled() || !CheckReady()) return;
    Participation(game,player);
    Factions(game,player);
    Map(game);
    if (!game.mUnknownD1) return;
    for (const auto& item:game.mPlayers) {
        const auto& p=item.second;
        if (!p.mUnknown2A && !p.mUnknown2B) {
            Message("Not storing leaderboards because you played with AI sucka");
            return;
        }
    }
    const bool assassination=Assassination(game);
    if (!assassination && !gpg::ByteString::StartsWithNoCase(game.mVictory.c_str(),"domination")) {
        Message("leaderboards are only for Assassination or Supremacy");
        return;
    }
    auto& mode=mCatalog.tables[assassination?1:2];
    Outcome(mode,s);
    ScoreTime(mode,s);
    Counters(mode,s);
    if (assassination && game.mUnknown1A5) Ranked(s);
    auto& shared=mCatalog.tables[4];
    ScoreTime(shared,s);
    Counters(shared,s);
    Outcome(shared,s);
}

void LeaderboardScores::Bind(GSMScoreServices& host,std::weak_ptr<LeaderboardScores> weak) {
    host.leaderboard=[weak](const auto& player,const auto& game,const auto& score) {
        if (auto owner=weak.lock()) owner->Submit(player,game,score);
    };
}
} // namespace Moho
