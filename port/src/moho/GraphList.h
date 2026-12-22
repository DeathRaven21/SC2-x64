#pragma once
#include <iterator>
#include <list>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace Moho {
struct CommandEdge;
struct CommandWaypoint;

template<class K,class V>
using GraphList=std::list<std::pair<const K,V>>;

void CopyWaypoint(CommandWaypoint&,const CommandWaypoint&);                    // 0xa2b570

// 0xa2e1c0, 0xa2e660, 0xa2e830. The original checks the payload width,
// excluding the pair of list links and including key padding.
template<class V>
void CheckGraphListSize(std::size_t size) {
    static_assert(std::is_same_v<V,float> || std::is_same_v<V,CommandWaypoint> ||
                  std::is_same_v<V,CommandEdge>);
    constexpr unsigned width=std::is_same_v<V,float>?8:
                             std::is_same_v<V,CommandWaypoint>?128:36;
    if (size>=0xffffffffu/width) throw std::length_error("list<T> too long");
}

// 0xa30a70, 0xa30b50, 0xa30c10. Keep the insertion position stable while
// copying in source order. Roll back the new nodes if a construction fails.
template<class K,class V>
void InsertGraphRange(GraphList<K,V>& out,typename GraphList<K,V>::iterator position,
                      typename GraphList<K,V>::const_iterator first,
                      typename GraphList<K,V>::const_iterator last) {
    auto before=out.size();
    try {
        for (;first!=last;++first) {
            CheckGraphListSize<V>(out.size());
            if constexpr (std::is_same_v<V,CommandWaypoint>) {
                auto it=out.emplace(position,std::piecewise_construct,
                                    std::forward_as_tuple(first->first),std::tuple<>{});
                CopyWaypoint(it->second,first->second);
            } else out.insert(position,*first);
        }
    } catch (...) {
        while (out.size()>before) out.erase(std::prev(position));
        throw;
    }
}
} // namespace Moho