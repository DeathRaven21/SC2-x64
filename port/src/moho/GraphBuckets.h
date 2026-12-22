#pragma once
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
// The command graph stores a list iterator for each bucket boundary. Each
// iterator occupied one word on x86, including the trailing end iterator.
template<class T>
class GraphBuckets {
    std::vector<T> entries;
public:
    bool empty() const { return entries.empty(); }
    std::size_t size() const { return entries.size(); }
    std::size_t capacity() const { return entries.capacity(); }
    auto begin() { return entries.begin(); }
    auto end() { return entries.end(); }
    auto begin() const { return entries.begin(); }
    auto end() const { return entries.end(); }
    T& operator[](std::size_t i) { return entries[i]; }
    const T& operator[](std::size_t i) const { return entries[i]; }
    void clear() { entries.clear(); }

    // 0xa2e8e0, 0xa2ec30, 0xa2ef30. Capture the iterator before growing or
    // shifting the suffix because the source can itself be a bucket entry.
    void Insert(std::size_t at,std::size_t count,T value) {
        if (!count) return;
        auto needed=SimVectorCount<4>(size()+SimVectorCount<4>(count));
        if (needed>capacity()) {
            auto next=capacity()+capacity()/2;
            entries.reserve(next>0x3fffffffu || next<needed?needed:next);
        }
        entries.insert(entries.begin()+at,count,value);
    }
    void resize(std::size_t count,T value=T{}) {
        if (count<size()) entries.erase(entries.begin()+count,entries.end());
        else Insert(size(),count-size(),value);
    }
    void assign(std::size_t count,T value) {                                  // 0xa2d1e0, 0xa2ddf0, 0xa2e280
        clear();
        Insert(0,count,value);
    }
};
} // namespace Moho