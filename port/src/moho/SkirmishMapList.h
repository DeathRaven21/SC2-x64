#pragma once
#include "GameSort.h"
#include "SimVectorCount.h"
#include "SkirmishSetup.h"

namespace Moho::skirmish {
using Map=SkirmishSetup::Map;
using Catalog=std::vector<Map>;

// The army name and its coordinate pair occupy separate 28- and
// 16-byte vectors on x86. Keep them together, including during shifts.
inline void InsertStart(Map& map,std::size_t pos,SkirmishSetup::Start start) {  // 0xac4180
    auto& starts=map.starts;
    if (pos>starts.size()) throw std::out_of_range("start insertion");
    if (starts.size()==starts.capacity())
        starts.reserve(SimVectorAppendCapacity<28>(starts.size()));
    starts.insert(starts.begin()+pos,std::move(start));
}

inline void AddStart(Map& map,SkirmishSetup::Start start) {                     // 0xac3950
    InsertStart(map,map.starts.size(),std::move(start));
}

using Candidates=std::vector<const Map*>;
inline void InsertCandidate(Candidates& list,std::size_t pos,const Map* map) {  // 0xac48c0
    if (pos>list.size()) throw std::out_of_range("candidate insertion");
    if (list.size()==list.capacity())
        list.reserve(SimVectorAppendCapacity<4>(list.size()));
    list.insert(list.begin()+pos,map);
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
