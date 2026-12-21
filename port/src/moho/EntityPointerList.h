#pragma once
#include <stdexcept>
#include <vector>

namespace Moho {
class Entity;

// Reserve in the original 4-byte pointer slots. The attacker's uniqueness
// scan pushes a single entry at a time, including null targets.
inline void ReserveEntityPointers(std::vector<Entity*>& v,std::size_t count) {  // 0x69a200
    if (count>0x3fffffffu) throw std::length_error("vector<T> too long");      // 0x69b340
    v.reserve(count);
}
inline void AppendEntityPointer(std::vector<Entity*>& v,Entity* entry) {       // 0x699380
    if (v.size()==v.capacity()) {
        auto growth=v.capacity()+v.capacity()/2;                             // 0x69b160
        ReserveEntityPointers(v,growth>0x3fffffffu || growth<=v.size() ? v.size()+1:growth);
    }
    v.push_back(entry);
}
} // namespace Moho
