#pragma once
#include "GameSort.h"
#include <string>
#include <vector>

namespace Moho::ui {
// The original 0x74-byte comparison object is also a full scoreboard
// record. A sort copies the object by value but only reads the scores of
// its two pointer arguments. Equal scores retain the PC's swap order.
struct ScoreboardPlayer {
    int player=-1;                                                            // +0
    std::string name;                                                         // +4
    int score=-1;                                                             // +0x20
    std::string flag,faction;                                                 // +0x24, +0x40
    bool muted=false;
    int army=-1,team=-1;                                                      // +0x60, +0x64
    bool mic=false;
    unsigned unknown6C=0,unknown70=0;

    bool operator()(const ScoreboardPlayer* a,const ScoreboardPlayer* b) const {
        return a->score>b->score;                                             // 0xc076f0
    }
};
inline void SortScoreboard(std::vector<ScoreboardPlayer*>& players,int budget) {
    GameSort(players.begin(),players.end(),budget,ScoreboardPlayer{});         // 0xc0e260
}
inline void SortScoreboard(std::vector<ScoreboardPlayer*>& players) {
    SortScoreboard(players,int(players.size()));                             // 0xc0ddd0
}
} // namespace Moho::ui
