#include "SteamRating.h"
#include <cmath>

namespace Moho {
void SteamRatingMean::Add(float sample) {
    value = static_cast<float>(count) * value + sample;
    value /= static_cast<float>(++count);
}

void AdjustSteamRatings(float& player, float& opponent, bool won) {
    // Both probabilities use the same pre-match ratings. The original
    // computes them independently, rounding each updated rating to float.
    const double a = player;
    const double b = opponent;
    const auto update = [](double first, double second, bool victory) {
        const double expected = 1.0 / (1.0 + std::pow(10.0, (second - first) * 0.0025));
        return static_cast<float>(first + 32.0 * (static_cast<int>(victory) - expected));
    };
    player = update(a, b, won);
    opponent = update(b, a, !won);
}
} // namespace Moho
