#pragma once
#include "GSMGameData.h"
#include "../gpg/FloatMath.h"

namespace Moho::gsm {
inline void RoundPlayer(GSMPlayerData& value) {
    value.mUnknown0C=gpg::LoadX87(value.mUnknown0C);
    value.mUnknown38=gpg::LoadX87(value.mUnknown38);
}

inline void RoundRatings(GSMGameData& target) {
    target.mUnknown1A8=gpg::LoadX87(target.mUnknown1A8);
    target.mUnknown1AC=gpg::LoadX87(target.mUnknown1AC);
    target.mUnknown1B0=gpg::LoadX87(target.mUnknown1B0);
}

inline GSMGameData CopyGame(const GSMGameData& source) {                         // 0xa798a0, 0xafe200
    GSMGameData result(source);
    for (auto& player:result.mPlayers) RoundPlayer(player.second);
    RoundRatings(result);
    return result;
}

inline void AssignGame(GSMGameData& target,const GSMGameData& source) {               // 0xad4790
    // The tree assignment avoids recopying its nodes on self-assignment.
    // The last three floats always pass through FLD/FSTP.
    if (&target!=&source) {
        target=source;
        for (auto& player:target.mPlayers) RoundPlayer(player.second);
    }
    RoundRatings(target);
}
} // namespace Moho::gsm