#pragma once
#include "GameSort.h"
#include "SimVectorCount.h"
#include "SkirmishSetup.h"

namespace Moho::skirmish {
using Map=SkirmishSetup::Map;
using Catalog=std::vector<Map>;

// The original stores each start's army and the two coordinates in
// separate vectors. Keep each record together while moving a map.
inline void AddStart(Map& map,SkirmishSetup::Start start) {                     // 0xac3950
    auto& starts=map.starts;
    if (starts.size()==starts.capacity())
        starts.reserve(SimVectorAppendCapacity<28>(starts.size()));
    starts.push_back(std::move(start));
}

// Capture the input before possible reallocation, including a copy of a
// map already present in this list.
inline Catalog::iterator Insert(Catalog& maps,std::size_t pos,Map value) {      // 0xac3dd0
    if (pos>maps.size()) throw std::out_of_range("map insertion");
    if (maps.size()==maps.capacity())
        maps.reserve(SimVectorAppendCapacity<0x114>(maps.size()));
    return maps.insert(maps.begin()+pos,std::move(value));
}

// The PC game partitions on the localized title without an ID tiebreak.
// Large lists can reorder equal names when the pivot is chosen.
inline void Sort(Catalog& maps,int budget) {                                   // 0xac53f0
    GameSort(maps.begin(),maps.end(),budget,[](const Map& a,const Map& b) {
        return a.name<b.name;
    });
}
} // namespace Moho::skirmish
