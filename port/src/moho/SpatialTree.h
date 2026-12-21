#pragma once
#include "gpg/Geometry.h"
#include "gpg/fastvector.h"
#include <list>
#include <memory>

namespace Moho {
namespace draw { struct Ray; struct Frustum; struct Camera; }
namespace spatial {
struct Item;
struct Bucket;
struct Storage;
}
class SpatialTree;
struct SpatialTreeProbe;

// Render and session indexes store each object once. The low X/Z corner
// determines its cell. The bounding boxes used to prune a query can extend
// beyond the cell in all three directions.
class SpatialTreeEntry {
    friend struct spatial::Bucket;
    friend struct spatial::Storage;
    friend struct SpatialTreeProbe;
public:
    SpatialTreeEntry()=default;
    ~SpatialTreeEntry() { Detach(); }
    SpatialTreeEntry(const SpatialTreeEntry&)=delete;
    SpatialTreeEntry& operator=(const SpatialTreeEntry&)=delete;

    // The object pointer is borrowed. An entry stays pending until Update.
    void Attach(SpatialTree&,void* object,unsigned flags);                     // 0x532710
    void Attach(SpatialTree&,void* object,unsigned flags,const gpg::AxisAlignedBox&); // 0x532830
    void Detach();                                                            // 0x532850, 0x5328a0
    void Update(const gpg::AxisAlignedBox&);                                  // 0x5328b0
    void SetOrder(float);                                                     // 0x5327a0
    void Refit();                                                             // 0x532a10
    bool Attached() const { return mTree!=nullptr; }
private:
    SpatialTree* mTree=nullptr;
    spatial::Bucket* mBucket=nullptr;
    std::list<spatial::Item>::iterator mSlot;
    void Insert(spatial::Bucket&,spatial::Item);
};

class SpatialTree {
    friend class SpatialTreeEntry;
    friend struct SpatialTreeProbe;
public:
    SpatialTree();                                                             // 0x532a30
    ~SpatialTree();                                                            // 0x532ae0
    SpatialTree(const SpatialTree&)=delete;
    SpatialTree& operator=(const SpatialTree&)=delete;
    // Changing dimensions releases the entries in the old grid. Pending
    // entries and entries outside the grid belong to separate lists.
    void Resize(int width,int height);                                         // 0x532bf0
    using Results=gpg::fastvector<void*>;
    bool Empty() const;                                                       // 0x534d90
    // Append to an initialized vector. Return the total including prior entries.
    std::size_t Query(unsigned flags,Results&) const;                          // 0x534de0
    std::size_t Query(unsigned flags,const gpg::AxisAlignedBox&,Results&) const; // 0x534e60
    std::size_t Query(unsigned flags,const draw::Ray&,Results&) const;          // 0x534eb0
    // The sphere-only overload searches layer 0x100. Camera searches
    // can additionally limit results by a sphere and the LOD span.
    std::size_t Query(const gpg::Sphere&,Results&) const;                     // 0x534f00
    std::size_t Query(unsigned flags,const draw::Frustum&,Results&) const;     // 0x534f50
    std::size_t QueryView(unsigned flags,const draw::Frustum&,gpg::Vector3 direction,
                          gpg::Vector4 span,const gpg::Sphere* limit,Results&) const; // 0x534fe0, 0x535070
    std::size_t QueryView(unsigned flags,const draw::Camera&,const gpg::Sphere* limit,Results&) const;
    void DebugBounds(gpg::fastvector<gpg::AxisAlignedBox>&) const;             // 0x5351e0
private:
    std::unique_ptr<spatial::Storage> mStorage;
};

} // namespace Moho
