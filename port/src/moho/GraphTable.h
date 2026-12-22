#pragma once
#include "GraphBuckets.h"
#include "GraphList.h"
#include <cstdint>
#include <functional>

namespace Moho {
// The order of nodes within the original hash tables is observable. Picking
// walks this list, as do both render passes and the arrival-time traversal.
namespace graph_detail {
inline unsigned Mix(unsigned key) {
    key&=0x7fffffffu;
    int value=int((key%127773u)*16807u)-int((key/127773u)*2836u);
    return unsigned(value<0 ? value+0x7fffffff:value);
}

inline unsigned Hash(int value) { return Mix(unsigned(value)^0xdeadbeefu); }   // 0xa2be80
template<class T> unsigned Hash(T* value) {                                   // 0xa2b720
    return Mix(unsigned(reinterpret_cast<std::uintptr_t>(value))^0xdeadbeefu);
}

using Ends=std::pair<CommandWaypoint*,CommandWaypoint*>;
inline unsigned Hash(const Ends& key) {                                       // 0xa2d060
    auto a=unsigned(reinterpret_cast<std::uintptr_t>(key.first));
    auto b=unsigned(reinterpret_cast<std::uintptr_t>(key.second));
    return Mix((b^a)*0xd259u+b*0x1eefu+a*0xf17u);
}
template<class K> bool Before(const K& a,const K& b) { return std::less<K>{}(a,b); }
inline bool Before(const Ends& a,const Ends& b) {
    return a.first==b.first ? Before(a.second,b.second):Before(a.first,b.first);
}
} // namespace graph_detail

template<class K,class V>
class GraphTable {
    using List=GraphList<K,V>;
    using Iterator=typename List::iterator;
    List items;
    GraphBuckets<Iterator> offsets;

    Iterator Locate(const K& key,std::size_t bucket) const {
        auto it=offsets[bucket];
        while (it!=offsets[bucket+1] && graph_detail::Before(it->first,key)) ++it;
        return it;
    }

    void Mark(std::size_t bucket,Iterator previous,Iterator it) {
        // Empty buckets also point to the first entry of the next occupied
        // bucket. Only boundaries that pointed at the insertion site move.
        while (offsets[bucket]==previous) {
            offsets[bucket]=it;
            if (!bucket) break;
            --bucket;
        }
    }

    void Grow() {
        auto count=BucketCount();
        if (float(items.size())/float(count)<=4.f) return;
        for (int i=0;i<3 && count<=0x1ffffffeu;++i) count*=2;
        if (count==BucketCount()) return;
        offsets.resize(count+1,items.end());
        for (auto& pos:offsets) pos=items.end();
        // Splice entries into the sorted suffix. Existing waypoint and edge
        // pointers (and their weak links) must survive a bucket expansion.
        while (items.begin()!=offsets[0]) {
            auto it=items.begin();
            auto bucket=Bucket(it->first);
            auto pos=Locate(it->first,bucket);
            items.splice(pos,items,it);
            Mark(bucket,pos,it);
        }
    }
public:
    GraphTable() { offsets.assign(9,items.end()); }
    GraphTable(const GraphTable&)=delete;
    GraphTable& operator=(const GraphTable&)=delete;
    std::size_t size() const { return items.size(); }
    std::size_t BucketCount() const { return offsets.size()-1; }
    std::size_t Bucket(const K& key) const { return graph_detail::Hash(key)&(BucketCount()-1); }
    auto begin() { return items.begin(); }
    auto end() { return items.end(); }
    auto begin() const { return items.begin(); }
    auto end() const { return items.end(); }
    auto find(const K& key) const {
        auto bucket=Bucket(key);
        auto it=Locate(key,bucket);
        return it==offsets[bucket+1] || it->first!=key ? items.end():typename List::const_iterator(it);
    }
    auto find(const K& key) {
        auto bucket=Bucket(key);
        auto it=Locate(key,bucket);
        return it==offsets[bucket+1] || it->first!=key ? items.end():it;
    }
    auto equal_range(const K& key) const {                                    // 0xa2a6c0
        auto it=find(key);
        return std::make_pair(it,it==end()?it:std::next(it));
    }

    // 0xa2b7a0, 0xa2bab0, 0xa2ab30. Each bucket is sorted by the complete
    // native key. Only bucket selection uses the low 32 bits of each address.
    template<class... Args>
    std::pair<Iterator,bool> try_emplace(const K& key,Args&&... args) {
        auto bucket=Bucket(key);
        auto pos=Locate(key,bucket);
        if (pos!=offsets[bucket+1] && pos->first==key) return {pos,false};
        CheckGraphListSize<V>(size());
        auto it=items.emplace(pos,std::piecewise_construct,std::forward_as_tuple(key),
                              std::forward_as_tuple(std::forward<Args>(args)...));
        Mark(bucket,pos,it);
        Grow();
        return {it,true};
    }
    V& operator[](const K& key) { return try_emplace(key).first->second; }
    void clear() {                                                             // 0xa29f10
        items.clear();
        offsets.assign(9,items.end());
    }
};
} // namespace Moho
