#include "GameApplicationStats.h"
#include "StatValues.h"
#include "gpg/Str.h"
#include "gpg/PageHeap.h"
#include <cmath>

namespace Moho {
std::string GameApplicationStats::Size(std::int32_t bytes) {
    if (bytes>=-1024 && bytes<=1024) return gpg::STR_Printf("%dB",bytes);
    auto* unit="KMG";
    // The signed shifts precede the float conversion, including for negative
    // totals. Preserve the rounding at each 1024-fold increase in units.
    while (bytes>=1048576 || bytes<=-1048576) { bytes>>=10;++unit; }
    float value=float(bytes)/1024.f;
    auto magnitude=std::fabs(value);
    auto* format=magnitude<10?"%.3f%c":magnitude<100?"%.2f%c":"%.1f%c";
    return gpg::STR_Printf(format,double(value),*unit);
}

// The caller holds the statistics-tree mutex through lookup and update.
// Rebind cached nodes if a removal may have invalidated their addresses.
void GameApplicationStats::Publish(unsigned index,std::uint32_t value) {
    static constexpr const char* keys[]{
        "Heap_Address Space_Commit","Heap_Address Space_Reserve","Heap_Address Space_Free",
        "Heap_Address Space_Regions","Heap_Address Space_Allocations","Heap_Reserved",
        "Heap_Committed","Heap_Total","Heap_InSmallBlocks","Heap_InUse","Heap_TotalCheck"
    };
    if (generation!=stats.mRemovalGeneration) {
        cache.fill(nullptr);
        generation=stats.mRemovalGeneration;
    }
    bool counter=index==3 || index==4;
    auto& item=cache[index];
    if (!item) {
        bool created=false;
        item=stats.FindUnlocked(keys[index],true,&created);
        if (created) item->SetType(counter?STAT_TYPE_INT:STAT_TYPE_STRING);
        SetStatMode(*item,STAT_PULSE_NONE);
    }
    if (counter) SetStatValue(*item,int(value));
    else SetStatValue(*item,Size(std::int32_t(value)));
}

void GameApplicationStats::AddressSpace(const std::vector<Region>& regions) {
    std::uint32_t totals[5]{};
    std::uint32_t previous=~0u;
    std::uint64_t covered=0;
    for (const auto& region:regions) {
        ++totals[3];
        if (region.allocation && region.allocation!=previous) {
            ++totals[4];
            previous=region.allocation;
        }
        switch (region.state) {
        case Region::Commit: totals[0]+=region.bytes;break;
        case Region::Reserve: totals[1]+=region.bytes;break;
        case Region::Free: totals[2]+=region.bytes;break;
        default: break;
        }
        covered+=region.bytes;
        if (covered>=0x80000000u) break;
    }
    std::unique_lock guard(stats.mMutex);
    for (unsigned i=0;i<5;++i) Publish(i,totals[i]);
}

// The PC statistics tree has 32-bit counters. Keep the allocation
// accounting itself native width and narrow at this display boundary.
GameApplicationStats::Heap GameApplicationStats::ReadPageHeap() {
    const auto s=gpg::PageHeap::Stats();
    return {std::uint32_t(s.reserved),std::uint32_t(s.committed),std::uint32_t(s.provided),
            std::uint32_t(s.available),std::uint32_t(s.used)};
}

void GameApplicationStats::UpdateHeap(const Heap& heap) {
    std::unique_lock guard(stats.mMutex);
    Publish(5,heap.reserved);
    Publish(6,heap.committed);
    Publish(7,heap.total);
    Publish(8,heap.small);
    Publish(9,heap.inUse);
    Publish(10,heap.small+heap.inUse);
}
} // namespace Moho
