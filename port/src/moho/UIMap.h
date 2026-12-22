#pragma once
#include <cstddef>
#include <stdexcept>

namespace Moho::ui {
// The original limit uses the x86 key/value pair width and excludes a
// slot for the sentinel. Existing keys are still assignable at the limit.
template<std::size_t bytes>
constexpr void CheckMapSize(std::size_t size) {
    if (size>=0xffffffffu/bytes-1) throw std::length_error("map/set<T> too long");
}
template<std::size_t bytes,class Map>
auto& MapSlot(Map& items,const typename Map::key_type& key) {
    auto it=items.lower_bound(key);
    if (it==items.end() || items.key_comp()(key,it->first)) {
        CheckMapSize<bytes>(items.size());
        it=items.emplace_hint(it,key,typename Map::mapped_type{});
    }
    return it->second;
}
} // namespace Moho::ui