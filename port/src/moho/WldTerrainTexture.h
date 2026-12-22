#pragma once
#include "WldTerrainRes.h"
#include "SimVectorCount.h"

namespace Moho::detail {
inline void CheckEnvironmentCount(std::size_t count) {                          // 0xa98370
    if (count>=0x03fffffeu) throw std::length_error("map/set<T> too long");
}

// Two original 28-byte strings per entry. Take a copy before any reserve
// because insertion can use a record from the output vector itself.
inline auto InsertEnvironment(CWldTerrainRes::EnvironmentNames& out,
                              std::size_t index,CWldTerrainRes::EnvironmentNames::value_type entry) {
    if (index>out.size()) throw std::out_of_range("environment insertion");
    if (out.size()==out.capacity()) out.reserve(SimVectorAppendCapacity<56>(out.size()));
    return out.insert(out.begin()+index,std::move(entry));                      // 0xa987d0
}
} // namespace Moho::detail
