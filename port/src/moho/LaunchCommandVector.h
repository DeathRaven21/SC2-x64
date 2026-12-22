#pragma once
#include "LaunchInfo.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
using LaunchCommandSources=std::vector<LaunchCommandSource>;

inline void InsertLaunchCommandSources(LaunchCommandSources& v,std::size_t at,
                                        std::size_t count,const LaunchCommandSource& value) { // 0xa75280
    if (at>v.size()) throw std::out_of_range("launch command source index");
    if (!count) return;
    constexpr std::size_t maxCount=0xffffffffu/36;
    if (count>maxCount || v.size()>maxCount-count) throw std::length_error("vector<T> too long");
    const auto n=v.size()+count;
    if (n<=v.capacity()) {
        auto saved=value;                                                       // 0x88e940, may alias v
        v.insert(v.begin()+at,count,saved);
        return;
    }
    // The old allocation remains alive until all three runs have been
    // constructed. This also preserves an input taken from either side.
    auto growth=v.capacity()+v.capacity()/2;
    LaunchCommandSources next;
    next.reserve(growth>maxCount ? n:std::max(n,growth));
    next.insert(next.end(),v.begin(),v.begin()+at);
    next.insert(next.end(),count,value);
    next.insert(next.end(),v.begin()+at,v.end());
    v.swap(next);
}

inline auto EraseLaunchCommandSources(LaunchCommandSources& v,std::size_t first,
                                      std::size_t last) {                         // 0xa75230
    if (last<first || last>v.size()) throw std::out_of_range("launch command source range");
    return v.erase(v.begin()+first,v.begin()+last);
}

inline void ResizeLaunchCommandSources(LaunchCommandSources& v,std::size_t n) {    // 0xa74f90, 0xa75150
    if (n<v.size()) EraseLaunchCommandSources(v,n,v.size());
    else if (n>v.size()) InsertLaunchCommandSources(v,v.size(),n-v.size(),{});
}
} // namespace Moho
