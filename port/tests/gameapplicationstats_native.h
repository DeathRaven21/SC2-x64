#pragma once
#include "GameApplicationStats.h"
#include "StatValues.h"
#include "gameapplicationstats_fixture.h"

namespace appstats {
using namespace Moho;
inline std::vector<GameApplicationStats::Region> NativeRegions(const std::vector<Region>& values) {
    std::vector<GameApplicationStats::Region> out;
    for (auto r:values) out.push_back({r.allocation,r.bytes,GameApplicationStats::Region::State(r.state)});
    return out;
}
inline void Dump(EngineStats& stats,U index) {
    auto* n=stats.GetItem(names[index],false);
    Check(n);
    Item(n->mType,n->mMode,n->mValue,n->mString.c_str());
    if (!trial) SetStatMode(*n,STAT_PULSE_TICK);
}
} // namespace appstats
