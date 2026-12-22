#pragma once

namespace Moho {
struct SteamRatingMean {
    float value = 0;
    int count = 0;

    void Add(float sample);
};

// The caller applies the minimum rating after all rounds have finished.
void AdjustSteamRatings(float& player, float& opponent, bool won);
} // namespace Moho
