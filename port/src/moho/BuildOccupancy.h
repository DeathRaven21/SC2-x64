#pragma once
#include "SimulationCoords.h"
#include "SpatialDB.h"
#include "gpg/BitArray2D.h"

namespace Moho {
namespace draw { struct Box3f; }
class CColPrimitiveBase;
class IResources;
class UnitContactIndex;
class RaisedPlatformIndex;
class CommandLine;
class RUnitBlueprint;
struct BuildSite;
// The radius query writes only the entity. Other collision queries also
// supply the two accompanying words.
struct SpatialHit {
    unsigned type;
    Entity* entity;
    float value;
};

// The first word of an entity contact is a second entity pointer. Keep
// both pointers at native width when crossing the spatial query boundary.
struct SpatialEntityHit {
    Entity* source;
    Entity* entity;
    float value;
};

struct SpatialSegmentHit {
    Entity* entity;
    gpg::Vector3 position;
    float distance;
};

bool IntersectEntitySegment(Entity&,gpg::Vector3 from,gpg::Vector3 to,SpatialSegmentHit&); // 0x761720
bool IntersectEntityPrimitive(Entity&,const CColPrimitiveBase&,SpatialHit&);               // 0x761750

// Non-owning view of the terrain, occupancy masks at +0x50138 and +0x5014c,
// the optional spatial database and reservation mask at +0x50160.
// The owner outlives this view.
struct BuildOccupancy {
    const STIMap& map;
    gpg::BitArray2D& ground;
    gpg::BitArray2D& water;
    SpatialDB* db=nullptr;                                                    // +0x04
    gpg::BitArray2D* reserved=nullptr;                                         // +0x50160

    mutable bool dirty=false;                                                // +0x50174 bit 0

    UnitContactIndex* contacts=nullptr;                                        // +0x280b8

    RaisedPlatformIndex* platforms=nullptr;                                    // +0x38

    using Entities=gpg::fastvector<Entity*>;
    using Hits=gpg::fastvector<SpatialHit>;
    void QueryArea(SpatialArea,unsigned flags,Entities&) const;                 // 0x83ece0
    void QueryLine(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,Entities&) const; // 0x83ed20
    void QuerySegment(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,
                      gpg::fastvector<SpatialSegmentHit>&) const;             // 0x83e740
    void QueryRadius(const gpg::Vector3& center,float radius,unsigned flags,Hits&) const; // 0x83e190

    void QueryBox(const gpg::AxisAlignedBox&,unsigned flags,Entities&) const;  // 0x83db20
    void QueryEntity(Entity& source,unsigned flags,
                     gpg::fastvector<SpatialEntityHit>&) const;                // 0x83e570
    void QueryOrientedBox(const draw::Box3f&,unsigned flags,Hits&) const;     // 0x83dce0
    void QuerySphere(const gpg::Sphere&,unsigned flags,Hits&) const;          // 0x83de90
    void QueryRing(const gpg::Vector3&,float inner,float outer,Hits&) const;   // 0x83e360
    void QueryUnitBounds(const gpg::AxisAlignedBox&,Hits&) const;             // 0x83db50
    bool OverlapsSkirt(const gpg::Rect2f&) const;                             // 0x83c630
    bool CanBuild(const RUnitBlueprint&,const SFootprint&,SCoordsVec2,const IResources&,
                  BuildSite&,bool allowWater=false,const CommandLine* options=nullptr) const; // 0x83cca0
    void MarkFootprint(const SFootprint&,gpg::Rect2i,bool occupied) const;     // 0x83d9c0, 0x83da70
    void MarkFootprint(const SFootprint&,SOCellPos,bool occupied) const;       // 0x83da20, 0x83dad0

    static bool Occupied(const gpg::BitArray2D&,SOCellPos);                    // 0x83bf50
    static void Fill(gpg::BitArray2D&,gpg::Rect2i area,bool occupied);         // 0x83bf90
    static bool Any(const gpg::BitArray2D&,gpg::Rect2i area);                 // 0x83bfb0
    int CellLayers(SOCellPos,const SFootprint&,int layers=-1) const;           // 0x83c820
    int Layers(SOCellPos,const SFootprint&,int layers=-1) const;               // 0x83c8c0
    int CenterLayers(SCoordsVec2,const SFootprint&) const;                    // 0x83c980
    int PathLayers(SOCellPos,const SFootprint&,int layer) const;              // 0x83ca00
    bool PathClear(SOCellPos start,SOCellPos end,SCoordsVec2 offset,
                   const SFootprint&,int layer) const;                         // 0x83ca40
};
} // namespace Moho
