#pragma once
#include <cstdint>

namespace gpg {

// The original stores a pointer into words at +0x9c4. An index makes the
// state copyable without rebasing a pointer into the old instance.
struct Random {
    uint32_t words[625]{};
    uint32_t cursor = 0;
    int32_t remaining = -1;

    Random(); // 0xb8e400
    explicit Random(uint32_t seed) { Seed(seed); }
    static Random& Thread(); // 0xb8e460
    void SeedFromClock(); // 0xb8e440
    void Seed(uint32_t seed); // 0xb92410
    uint32_t Next(); // 0xb92450
    bool Bit() { return (Next() & 1) != 0; } // 0xb8e660
    uint32_t Integer(uint32_t high); // 0xb8e740
    uint32_t Integer(uint32_t low, uint32_t high); // 0xb8e780

    // Expose the x87 result before callers round to single precision.
    // The original float and double constants have different denominators.
    double Unit() { return Next()*0x1p-32; } // 0xb8e690
    double UnitInclusive() { return Next()*(1.0/4294967295.0); } // 0xb8e6b0
    double Uniform(float high) { return Unit()*high; } // 0xb8e6d0
    double Uniform(float low, float high) { return low+(double(high)-low)*Unit(); } // 0xb8e700
};

uint32_t AdvanceLcg(uint32_t& state); // 0xb925a0

} // namespace gpg
