#pragma once
#include "SimVectorCount.h"
#include <algorithm>
#include <vector>

namespace Moho {
// The event index, response list, repeat queue and skirmish item arrays
// borrow their targets.
// Their original capacity and length checks count four-byte pointers.
template<class T> void ReserveEventLinks(std::vector<T*>& links,std::size_t count) {
    links.reserve(SimVectorCount<4>(count));                                     // 0x938970, 0x938e60, 0x942a10, 0x950170
}

template<class T> void InsertEventLinks(std::vector<T*>& links,std::size_t index,
                                        std::size_t count,T* value) {              // 0x938af0, 0x939010, 0x943310, 0x9502f0
    if (index>links.size()) throw std::out_of_range("event link index");
    if (!count) return;
    constexpr std::size_t maxCount=0x3fffffffu;
    if (count>maxCount || links.size()>maxCount-count)
        throw std::length_error("vector<T> too long");
    auto n=links.size()+count;
    if (n>links.capacity()) {
        auto growth=links.capacity()+links.capacity()/2;
        ReserveEventLinks(links,growth<=maxCount ? std::max(growth,n):n);
    }
    links.insert(links.begin()+index,count,value);
}

template<class T> void AppendEventLink(std::vector<T*>& links,T* value) {
    if (links.size()<links.capacity()) links.push_back(value);
    else InsertEventLinks(links,links.size(),1,value);
}
} // namespace Moho
