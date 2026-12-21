#pragma once
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include "gpg/fastvector.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace Moho {

struct SpatialArea {
    std::uint16_t x=0,y=0,width=0,height=0;
    bool operator==(SpatialArea a) const {
        return x==a.x && y==a.y && width==a.width && height==a.height;
    }
    bool operator!=(SpatialArea a) const { return !(*this==a); }

    static SpatialArea FromRect(gpg::Rect2i);                                // 0x52e110
    static SpatialArea FromRect(gpg::Rect2f);                                // 0x52e1b0
    static SpatialArea FromBox(const gpg::AxisAlignedBox&);                  // 0x52e250
};
static_assert(sizeof(SpatialArea)==8);

struct SpatialBoundsSource {
    virtual gpg::AxisAlignedBox Bounds() const=0;
protected:
    ~SpatialBoundsSource()=default;
};
class SpatialDB;
class Entity;

// One entry is embedded in each entity. Its address stays stable while
// linked and its database must outlive it. The original callers subtract
// 0x4c from each result, so the native entry exposes its owner directly.
class SpatialEntry {
    friend class SpatialDB;
public:
    SpatialEntry(SpatialDB& db,unsigned flags,Entity* owner=nullptr)
        : mDatabase(db),mFlags(flags),mOwner(owner) {}
    ~SpatialEntry();
    SpatialEntry(const SpatialEntry&)=delete;
    SpatialEntry& operator=(const SpatialEntry&)=delete;

    SpatialArea Area() const { return mArea; }
    Entity* Owner() const { return mOwner; }
    unsigned Flags() const { return mFlags; }
    void Update(const SpatialBoundsSource*);                                 // 0x52ec10
    void Update(const gpg::AxisAlignedBox&);                                 // 0x52ecb0
private:
    SpatialArea mArea;
    SpatialDB& mDatabase;
    bool mVisited=false;
    const unsigned mFlags;
    Entity* mOwner;
    void Move(SpatialArea);
    void Add(SpatialArea);                                                    // 0x52eb40
    void Remove();                                                           // 0x52ebb0
};

class SpatialDB {
    friend class SpatialEntry;
public:
    using Results=gpg::fastvector<SpatialEntry*>;
    explicit SpatialDB(unsigned mapWidth,unsigned mapHeight);                // 0x52e390, 0x83ecb0
    ~SpatialDB()=default;                                                    // 0x52e480, 0x83ecd0
    SpatialDB(const SpatialDB&)=delete;
    SpatialDB& operator=(const SpatialDB&)=delete;

    unsigned Width() const { return mWidth; }
    unsigned Height() const { return mHeight; }
    unsigned Mask() const { return mMask; }
    unsigned Shift() const { return mShift; }
    std::size_t FreeLinks() const { return mFreeCount; }
    std::size_t BlockCount() const { return mBlocks.size(); }

    // Broad-phase queries return borrowing pointers, in traversal order.
    // They reset storage and remove duplicates within each single query.
    void Query(SpatialArea,unsigned flags,Results&) const;                     // 0x52e680
    void QueryLine(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,Results&) const; // 0x52e880
private:
    struct ClearMarkers;
    struct Link { Link* next; SpatialEntry* item; };
    static constexpr unsigned BlockSize=8192;
    unsigned mWidth,mHeight,mMask,mShift;
    std::vector<Link*> mCells[3];
    Link* mFree=nullptr;
    std::size_t mFreeCount=0;
    std::vector<std::unique_ptr<Link[]>> mBlocks;
    void Reserve(std::size_t needed);                                        // 0x52e4f0
    void Insert(unsigned index,SpatialEntry&);                               // 0x52e590
    void Erase(unsigned index,SpatialEntry&);                                // 0x52e610
    void Collect(unsigned index,unsigned flags,bool line,Results&) const;
};

} // namespace Moho
