#pragma once
#include "SimVectorCount.h"
#include <list>
#include <map>
#include <vector>

namespace Moho {

// Slots and distance records held three words each. A bounds query
// stored a separate array of one-word pointers. Capture the input before
// a possible reallocation, including inserts from the same array.
template<std::size_t bytes,class T>
auto InsertLightRecord(std::vector<T>& values,std::size_t at,T value) {
    if (at>values.size()) throw std::out_of_range("light index");
    if (values.size()==values.capacity())
        values.reserve(SimVectorAppendCapacity<bytes>(values.size()));
    return values.insert(values.begin()+at,value);
}

// The free list is FIFO. Its ordered index holds stable list iterators
// and is also the membership test for a released ID.
struct DynamicLightStorage {
    struct Slot { void* data=nullptr; unsigned prev=0,next=0; };
    using Free=std::list<unsigned>;
    using Index=std::map<unsigned,Free::iterator>;
    std::vector<Slot> slots;
    Free free;
    Index index;

    DynamicLightStorage();
    DynamicLightStorage(const DynamicLightStorage&)=delete;
    DynamicLightStorage& operator=(const DynamicLightStorage&)=delete;
    unsigned Allocate(void* data);                                           // 0x9d54a0
    void Release(unsigned id);                                               // 0x9d54d0
    bool Active(unsigned id) const;                                          // 0x9d5540
    static void CheckFreeCount(std::size_t count) {                          // 0x9d7530
        if (count>=0x3fffffffu) throw std::length_error("list<T> too long");
    }
    static void CheckIndexCount(std::size_t count) {                         // 0x9d7720
        if (count>=0x1ffffffeu) throw std::length_error("map/set<T> too long");
    }
};
} // namespace Moho