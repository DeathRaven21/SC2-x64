#include "gpg/Random.h"
#include "gpg/Platform.h"

namespace gpg {

Random::Random() { SeedFromClock(); }

Random& Random::Thread() {
    static thread_local Random random;
    return random;
}

void Random::SeedFromClock() { Seed(PLAT_GetTickCount() | 1u); }

void Random::Seed(uint32_t seed) {
    remaining = 0;
    words[0] = seed | 1u;
    for (unsigned i = 1; i < 624; ++i) words[i] = 69069u*words[i-1];
}

uint32_t Random::Next() {
    if (remaining <= 0) {
        if (remaining < 0) Seed(4357);
        // The second part of the twist reads words already written on this pass.
        for (unsigned i = 0; i < 624; ++i) {
            uint32_t next = words[i == 623 ? 0 : i+1];
            uint32_t joined = (words[i] & 0x80000000u) | (next & 0x7fffffffu);
            words[i] = words[i < 227 ? i+397 : i-227] ^ (joined >> 1)
                       ^ ((next & 1) ? 0x9908b0dfu : 0);
        }
        cursor = 0;
        remaining = 624;
    }
    --remaining;
    uint32_t value = words[cursor++];
    value ^= value >> 11;
    value ^= (value & 0xff3a58adu) << 7;
    value ^= (value & 0xffffdf8cu) << 15;
    return value ^ (value >> 18);
}

uint32_t Random::Integer(uint32_t high) {
    return Integer(0,high);
}

uint32_t Random::Integer(uint32_t low, uint32_t high) {
    uint32_t span = high-low+1, word = Next();
    // A full-width interval wraps the divisor to zero in SC2. Keep the
    // consumed word and the interval's full width without a divide fault.
    return low+(span ? word%span : word);
}

uint32_t AdvanceLcg(uint32_t& state) {
    state = 1664525u*state+1013904223u;
    return state;
}

} // namespace gpg
