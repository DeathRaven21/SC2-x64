#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {
class EngineStats;
class StatItem;

// The application receives a snapshot from its host. Allocation ids only
// distinguish runs of regions. They are never interpreted as pointers.
class GameApplicationStats {
public:
    struct Region {
        std::uint32_t allocation,bytes;
        enum State : std::uint32_t { Commit=0x1000,Reserve=0x2000,Free=0x10000 } state;
    };
    struct Heap {
        std::uint32_t reserved=0,committed=0,total=0,small=0,inUse=0;
    };

    explicit GameApplicationStats(EngineStats& target):stats(target) {}
    static Heap ReadPageHeap();
    static std::string Size(std::int32_t);                                      // 0xc9dbd0
    void AddressSpace(const std::vector<Region>&);                              // 0xc9dcd0
    void UpdateHeap(const Heap&);                                               // 0xc9e082
private:
    EngineStats& stats;
    std::array<StatItem*,11> cache{};                                           // 0x18f9620..0x18f9648
    std::uint64_t generation=0;
    void Publish(unsigned,std::uint32_t);
};
} // namespace Moho
