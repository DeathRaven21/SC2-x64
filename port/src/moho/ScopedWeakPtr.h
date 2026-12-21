#pragma once
#include "Task.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace Moho {

// A link in a movable container needs its own place in the target's chain.
// Copying the two raw pointers would leave that chain pointing to old storage.
// The original weak-vector copy loop at 0x69fc20 inserts each copy at the head.
template<class T> struct ScopedWeakPtr : WeakPtr<T> {
    ScopedWeakPtr()=default;
    explicit ScopedWeakPtr(T* target) { this->Set(target); }
    ScopedWeakPtr(const ScopedWeakPtr& source) { WeakLink::Set(source.mOwner); }
    ScopedWeakPtr& operator=(const ScopedWeakPtr& source) {
        WeakLink::Set(source.mOwner);
        return *this;
    }
    ~ScopedWeakPtr() { WeakLink::Set(nullptr); }
};

// 0x7f6340. Weak-list order is observable even when the vector contents
// are identical. During a growth, link the inserted run first, then the old
// prefix and suffix, and finally detach all the old slots.
// 0x7e77b0 also applies this order to SBlackListInfo. Use the element
// count limit for the original record size, independent of the native ABI.
template<std::size_t limit,class Record>
auto InsertWeakRecords(std::vector<Record>& v,std::size_t index,std::size_t n,
                       const Record& source) {
    if (index>v.size()) throw std::out_of_range("weak vector index");
    if (v.size()>limit || n>limit-v.size()) throw std::length_error("vector<T> too long");
    const auto old=v.size();
    if (n && old+n>v.capacity()) {
        std::vector<Record> fresh;
        auto growth=v.capacity()+v.capacity()/2;
        fresh.reserve(growth<=limit ? std::max(growth,old+n) : old+n);
        fresh.resize(old+n);
        std::fill_n(fresh.begin()+index,n,source);
        std::copy_n(v.begin(),index,fresh.begin());
        std::copy(v.begin()+index,v.end(),fresh.begin()+index+n);
        v.swap(fresh);
    } else if (n) {
        Record saved(source);
        const auto tail=old-index;
        v.resize(old+n);
        if (tail<n) {
            std::copy_n(v.begin()+index,tail,v.begin()+index+n);
            std::fill(v.begin()+old,v.begin()+index+n,saved);
            std::fill(v.begin()+index,v.begin()+old,saved);
        } else {
            std::copy_n(v.begin()+old-n,n,v.begin()+old);
            std::copy_backward(v.begin()+index,v.begin()+old-n,v.begin()+old);
            std::fill_n(v.begin()+index,n,saved);
        }
    }
    return v.begin()+index;
}

template<class T>
auto InsertWeak(std::vector<ScopedWeakPtr<T>>& v,std::size_t index,std::size_t n,
                const ScopedWeakPtr<T>& source) {
    return InsertWeakRecords<0x1fffffffu>(v,index,n,source);
}
} // namespace Moho
