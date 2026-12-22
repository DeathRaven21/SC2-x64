#pragma once
#include "SteamConnObject.h"
#include "PatchableMetadata.h"

namespace Moho::matching {
using State=SteamConnObject::LobbyState;

// Calls are made in the provider's order, including both AverageRanking
// limits. GameFinder itself keeps the first value for a repeated key.
template<class Finder> bool Filters(const State& state,const GSMGameData& pending,
                                    const PatchableMetadata* metadata,Finder& finder) {
    const bool ranked=state.kind==2;
    const float center=float(int(state.rating));
    PatchableMetadata::Bracket bracket;
    if (!ranked && (!metadata || !metadata->FindBracket(center,bracket))) return false;
    finder.StringFilter("Ranked",ranked && pending.mUnknown1A5?"1":"0");
    finder.StringFilter("DLC1Enabled",pending.mUnknown1B7?"1":"0");
    finder.StringFilter("GSMLobbyType",std::to_string(pending.mUnknown1A0));
    finder.NumericFilter("MatchmakingLadder",state.ladder,0);
    if (ranked) {
        finder.NumericFilter("MinRanking",int(state.rating),-2);
        finder.NumericFilter("MaxRanking",int(state.rating),2);
        finder.NumericFilter("AverageRanking",int(State::Rank(center+state.range)),-2);
        finder.NumericFilter("AverageRanking",int(State::Rank(center-state.range)),2);
    } else {
        finder.StringFilter("Bracket",bracket.name);
    }
    finder.Search(0,3);
    return true;
}

template<class Driver> void Advance(State& state,float seconds,Driver& driver) {
    if (!state.progress || (state.kind!=1 && state.kind!=2)) return;
    const bool ranked=state.kind==2;                                          // 0xb0b290, 0xb0b830
    switch (state.progress) {
    case 1:
        driver.Offer();
        state.progress=ranked?5:2;
        state.elapsed=0;
        return;
    case 2:
        if (!ranked) return;
        break;
    case 3:
        if (ranked) break;
        state.progress=5;
        driver.Notify(4,true);
        return;
    case 4:
        if (!ranked) driver.QuickFailure();
        break;
    case 5:
        if (!ranked) return;
        state.elapsed+=seconds;
        if (state.elapsed>8.0f) {
            state.progress=6;
            state.elapsed=0;
        }
        return;
    case 6:
        if (!ranked) break;
        if (state.state==2) return;
        if (state.state!=3) state.progress=1;
        else if (driver.Republish()) state.progress=7;
        driver.Notify(1,true);
        return;
    case 7:
        if (!driver.Search()) {
            state.progress=0;
            break;
        }
        // A cancelled search can re-enter the provider during worker join.
        if (state.progress!=7) return;
        state.progress=8;
        driver.Notify(0,true);
        return;
    case 8:
        driver.Notify(0,true);
        return;
    case 9:
        driver.Select();
        return;
    case 10:
        state.progress=ranked && state.state==3?12:14;
        return;
    case 11:
        state.progress=ranked?5:1;
        return;
    case 12:
        if (!ranked) break;
        if (state.state==3) {
            driver.Release();
            state.progress=13;
        }
        return;
    case 13:
        if (!ranked) break;
        if (!state.state) {
            driver.Released();
            state.kind=2;
            state.progress=14;
            state.state=1;
        }
        return;
    case 14:
        driver.Join();
        return;
    case 15:
        driver.Notify(2,true);
        return;
    case 16:
        state.progress=9;
        return;
    case 17:
        if (!ranked) break;
        driver.Notify(4,true);
        return;
    case 18:
        state.elapsed=driver.Elapsed();
        if (ranked) {
            auto count=driver.Rounds();
            if (count && *count!=state.rankedValue) {
                state.rankedValue=*count;
                driver.Record(*count);
            }
        }
        return;
    }
    driver.Notify(5,false);
}
} // namespace Moho::matching
