#pragma once
#include <map>
#include <memory>
#include <stdexcept>

namespace Moho::draw {
// One retained placement model per pending build order, keyed by command ID.
// The reference tree stores 28-byte nodes on x86.
template<class T> struct PlacementQueue {
    using Handle=std::shared_ptr<T>;
    using Map=std::map<unsigned,Handle>;
    using Iterator=typename Map::iterator;
    Map entries;

    PlacementQueue()=default;
    PlacementQueue(const PlacementQueue&)=default;                           // 0xa55600
    PlacementQueue& operator=(const PlacementQueue& other) {                   // 0xa55690
        if (this!=&other) {
            Clear();
            entries=other.entries;
        }
        return *this;
    }
    ~PlacementQueue() { Clear(); }                                           // 0xa514a0

    static void CheckSize(std::size_t size) {
        if (size>=0x15555554u) throw std::length_error("map/set<T> too long"); // 0xa55718
    }
    std::pair<Iterator,bool> Insert(unsigned key,const Handle& value) {         // 0xa54c50
        auto it=entries.lower_bound(key);
        if (it!=entries.end() && it->first==key) return {it,false};
        CheckSize(entries.size());
        return {entries.emplace_hint(it,key,value),true};
    }
    Iterator Find(unsigned key) { return entries.find(key); }                  // 0xa54d10
    void Swap(PlacementQueue& other) { entries.swap(other.entries); }          // 0xa54d70
    Iterator Erase(Iterator first,Iterator last) {                             // 0xa563f0
        if (first==entries.begin() && last==entries.end()) {
            Clear();
            return entries.end();
        }
        while (first!=last) first=entries.erase(first);
        return first;
    }
    void Clear() {
        // Full erasure releases right subtree, node, then left subtree.
        for (auto it=entries.rbegin();it!=entries.rend();++it) it->second.reset(); // 0xa571a0
        entries.clear();
    }
};
} // namespace Moho::draw
