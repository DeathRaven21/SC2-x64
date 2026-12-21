#include "gpg/HaStar.h"
#include "gpg/Hash.h"
#include <cstring>
#include <unordered_map>

namespace gpg::HaStar {

// 0xb76b90..0xb76d10. Occupancy keys include the unused bits in all nine
// rows, and their original less-than predicate compares in reverse byte order.
uint32_t OccupationData::Hash() const { return HashBytes(rows, sizeof rows); }
bool OccupationData::operator<(const OccupationData& other) const {
    return std::memcmp(other.rows, rows, sizeof rows) < 0;
}
uint32_t SubclusterData::Hash() const {
    uint32_t h = HashMix(0x7bef2693, level);
    for (const auto& child : children) h = HashMix(h, child.Hash());
    return h;
}
bool SubclusterData::operator<(const SubclusterData& other) const {
    if (level != other.level) return level < other.level;
    for (unsigned i = 0; i < 16; ++i) {
        int cmp = children[i].Compare(other.children[i]);
        if (cmp) return cmp < 0;
    }
    return false;
}

namespace {
template<class Key> class ClusterInternalCache final : public Cluster::ICache {
    struct Hasher { size_t operator()(const Key& key) const { return key.Hash(); } };
    struct Equal {
        bool operator()(const Key& a, const Key& b) const { return !(a < b) && !(b < a); }
    };
    // Node addresses survive rehash. Each result stores a pointer to the
    // actual key in this map, not the temporary passed to Get.
    std::unordered_map<Key, Cluster::Data*, Hasher, Equal> entries;

public:
    ~ClusterInternalCache() { // 0xb76fa0 / 0xb771c0
        for (auto& entry : entries) {
            entry.second->cache = nullptr;
            entry.second->key = nullptr;
        }
    }

    Cluster Get(const Key& key) { // 0xb77020 / 0xb77220
        auto it = entries.find(key);
        if (it != entries.end()) return Cluster(it->second);
        auto result = key.Build();
        auto* block = result.Get();
        auto inserted = entries.emplace(key, block);
        block->cache = this;
        block->key = &inserted.first->first;
        return result;
    }
    unsigned Remove(const void* key) override { // 0xb77150 / 0xb77380
        // A parent key owns references to the children. Detach the node
        // before its destruction can release another key in this same map.
        auto removed = entries.extract(*static_cast<const Key*>(key));
        return removed.empty() ? 0 : 1;
    }
    size_t Size() const { return entries.size(); }
};
} // namespace

struct ClusterCache::Impl { // 0xb76d80, 0xb7a5d0 (parents destroyed first)
    ClusterInternalCache<OccupationData> cells;
    ClusterInternalCache<SubclusterData> parents;
};
ClusterCache::ClusterCache() : mImpl(std::make_shared<Impl>()) {} // 0xb76d10
Cluster ClusterCache::Get(const OccupationData& key) const { return mImpl->cells.Get(key); } // 0xb76f30
Cluster ClusterCache::Get(const SubclusterData& key) const { return mImpl->parents.Get(key); } // 0xb76f50
size_t ClusterCache::CellCount() const { return mImpl->cells.Size(); }
size_t ClusterCache::ParentCount() const { return mImpl->parents.Size(); }

} // namespace gpg::HaStar
