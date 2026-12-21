#include "ResearchFrameVector.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
void InsertResearchChanges(std::vector<ResearchChanges>& maps,std::size_t index,
                           std::size_t count,const ResearchChanges& value) {     // 0x883400
    const auto old=maps.size();
    if (index>old) throw std::out_of_range("research map index");
    constexpr auto limit=0xffffffffu/12;                                     // original tree header
    if (old>limit || count>limit-old) throw std::length_error("vector<T> too long");
    if (!count) return;
    const auto needed=old+count;
    if (needed>maps.capacity()) {
        std::vector<ResearchChanges> fresh;
        const auto growth=maps.capacity()+maps.capacity()/2;
        fresh.reserve(growth<=limit ? std::max(growth,needed):needed);
        fresh.resize(needed);
        std::fill_n(fresh.begin()+index,count,value);
        // 0x88cbd0 transfers both existing ranges by swapping tree headers.
        for (std::size_t i=0;i<old;++i)
            maps[i].swap(fresh[i<index?i:i+count]);
        maps.swap(fresh);
        return;
    }
    ResearchChanges saved(value);                                             // may refer to a shifted map
    maps.resize(needed);
    for (auto i=old;i>index;--i)
        maps[i-1].swap(maps[i-1+count]);                                       // 0x889e70
    std::fill_n(maps.begin()+index,count,saved);
}

void EraseResearchChanges(std::vector<ResearchChanges>& maps,
                          std::size_t first,std::size_t last) {                // 0x8833a0
    if (first>last || last>maps.size()) throw std::out_of_range("research map range");
    if (first==last) return;
    // 0x889dc0 assigns the surviving suffix into the vacated slots.
    std::copy(maps.begin()+last,maps.end(),maps.begin()+first);
    maps.resize(maps.size()-(last-first));
}

void ResizeResearchChanges(std::vector<ResearchChanges>& maps,std::size_t size,
                           ResearchChanges value) {                            // 0x881820
    if (size>maps.size()) InsertResearchChanges(maps,maps.size(),size-maps.size(),value);
    else if (size<maps.size()) EraseResearchChanges(maps,size,maps.size());
}
} // namespace Moho
