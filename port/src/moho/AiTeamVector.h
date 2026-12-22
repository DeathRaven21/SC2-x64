#pragma once
#include "AiSkirmishEvent.h"
#include "SimVectorCount.h"
#include <algorithm>
#include <type_traits>

namespace Moho {
template<class T> constexpr std::size_t TeamEntryWidth() {
    static_assert(std::is_same_v<T,AiSkirmishTeamManager::Target> ||
                  std::is_same_v<T,AiSkirmishTeamManager::Alert>);
    return std::is_same_v<T,AiSkirmishTeamManager::Target> ? 16:32;
}

template<class T> void ReserveTeamEntries(std::vector<T>& entries,std::size_t n) {
    entries.reserve(SimVectorCount<TeamEntryWidth<T>()>(n));                  // 0x978d40, 0x9791f0
}

template<class T> void InsertTeamEntries(std::vector<T>& entries,std::size_t at,
                                         std::size_t count,const T& entry) {  // 0x978ec0, 0x979350
    if (at>entries.size()) throw std::out_of_range("team entry index");
    if (!count) return;
    constexpr auto limit=0xffffffffu/TeamEntryWidth<T>();
    if (count>limit || entries.size()>limit-count) throw std::length_error("vector<T> too long");
    auto saved=entry;
    auto n=entries.size()+count;
    if (n>entries.capacity()) {
        auto growth=entries.capacity()+entries.capacity()/2;
        ReserveTeamEntries(entries,growth<=limit ? std::max(growth,n):n);
    }
    entries.insert(entries.begin()+at,count,saved);
}

template<class T> void AppendTeamEntry(std::vector<T>& entries,const T& entry) { // 0x977d80, 0x977ec0
    if (entries.size()<entries.capacity()) entries.push_back(entry);
    else InsertTeamEntries(entries,entries.size(),1,entry);
}
} // namespace Moho
