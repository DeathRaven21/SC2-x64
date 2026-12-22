#pragma once
#include "SimVectorCount.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {
// The PC updater never fills this vector. Destruction identifies an owned
// string in each 0x38 byte record. The remaining seven words are opaque.
struct LeaderboardEntry {
    std::string text;
    std::array<std::uint32_t,7> mUnknown1C{};
};

struct LeaderboardResults {
    std::vector<LeaderboardEntry> items;
    static constexpr std::size_t Count(std::size_t n) { return SimVectorCount<0x38>(n); }
    void Reserve(std::size_t n) { items.reserve(Count(n)); }
    void Release() { std::vector<LeaderboardEntry>().swap(items); }              // 0xc57f80
};
} // namespace Moho