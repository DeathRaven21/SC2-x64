#pragma once
#include "EffectBlueprint.h"
#include <cstdint>
#include <iterator>
#include <list>
#include <memory>
#include <vector>

namespace Moho {
// These three maps are also the effects' destruction queues. A bucket
// contains unsigned keys in ascending order. A key is the complete effect
// identity even if two different source strings have the same hash.
template<class T> class RuleEffectIndex {
public:
    struct Entry {
        std::uint32_t first;
        T* second;
        std::unique_ptr<T> owned;
    };
    using List=std::list<Entry>;
    using Iterator=typename List::const_iterator;
    using Result=std::pair<Iterator,bool>;

    RuleEffectIndex() : mStarts(9,mEntries.end()) {}                            // 0x5bbde0, 0x5bbf80, 0x5bc110
    RuleEffectIndex(const RuleEffectIndex&)=delete;
    RuleEffectIndex& operator=(const RuleEffectIndex&)=delete;

    Iterator begin() const { return mEntries.begin(); }
    Iterator end() const { return mEntries.end(); }
    std::size_t size() const { return mEntries.size(); }
    unsigned BucketCount() const { return unsigned(mStarts.size()-1); }
    unsigned Bucket(std::uint32_t key) const {                                 // 0x5c0950, 0x5c0c40
        auto n=(key^0xdeadbeefu)&0x7fffffffu;
        auto mixed=int(n%127773)*16807-int(n/127773)*2836;
        if (mixed<0) mixed+=0x7fffffff;
        return unsigned(mixed)&(BucketCount()-1);
    }
    Iterator find(std::uint32_t key) const {
        auto [position,found]=Locate(Bucket(key),key);
        return found ? position : end();
    }

    // Borrowed entries support catalogs sharing externally owned data.
    Result emplace(std::uint32_t key,T* value) { return Insert({key,value,{}}); }
    Result Adopt(std::uint32_t key,std::unique_ptr<T> value) {
        return Insert({key,value.get(),std::move(value)});
    }
    void DestroyOwned() {
        for (auto& entry:mEntries) if (entry.owned) {
            entry.owned.reset();
            entry.second=nullptr;
        }
    }

private:
    List mEntries;
    std::vector<Iterator> mStarts;

    Result Locate(unsigned bucket,std::uint32_t key) const {
        auto pos=mStarts[bucket+1];
        while (pos!=mStarts[bucket]) {
            auto prev=std::prev(pos);
            if (prev->first<key) break;
            if (prev->first==key) return {prev,true};
            pos=prev;
        }
        return {pos,false};
    }
    void UpdateStarts(unsigned bucket,Iterator before,Iterator inserted) {
        // The same node is the past-the-end position of the preceding
        // bucket and the beginning of any following empty buckets.
        while (mStarts[bucket]==before) {
            mStarts[bucket]=inserted;
            if (!bucket) break;
            --bucket;
        }
    }
    void Grow(unsigned count) {                                                 // 0x5d3520, 0x5d3660, 0x5d37a0
        mStarts.assign(std::size_t(count)+1,mEntries.end());
        List pending;
        pending.splice(pending.begin(),mEntries);
        while (!pending.empty()) {
            auto item=pending.begin();
            auto bucket=Bucket(item->first);
            auto [pos,found]=Locate(bucket,item->first);
            if (found) pending.erase(item);
            else {
                mEntries.splice(pos,pending,item);
                UpdateStarts(bucket,pos,item);
            }
        }
    }
    Result Insert(Entry item) {                                                // 0x5d2c20, 0x5d2db0, 0x5d2f40
        auto bucket=Bucket(item.first);
        auto [pos,found]=Locate(bucket,item.first);
        if (found) return {pos,false};
        auto node=mEntries.insert(pos,std::move(item));
        UpdateStarts(bucket,pos,node);
        auto count=BucketCount();
        if (size()>4ull*count && count<0x20000000u) {
            for (int i=0;i<3 && count<0x20000000u;++i) count*=2;
            Grow(count);
        }
        return {node,true};
    }
};
} // namespace Moho
