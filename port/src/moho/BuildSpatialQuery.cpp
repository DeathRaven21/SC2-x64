#include "BuildOccupancy.h"
#include "Entity.h"
#include "EntitySpatial.h"

namespace Moho {
namespace {
void CopyOwners(const SpatialDB::Results& entries,BuildOccupancy::Entities& entities) {
    entities.ResetStorage();
    for (auto* item:entries) {
        Entity* owner=item->Owner();
        entities.InsertRange(entities.end(),&owner,&owner+1);
    }
}
} // namespace

void BuildOccupancy::QueryArea(SpatialArea area,unsigned flags,Entities& entities) const {
    gpg::fastvector_n<SpatialEntry*,20> entries;
    if (db) db->Query(area,flags,entries);
    CopyOwners(entries,entities);
}

void BuildOccupancy::QueryLine(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,Entities& entities) const {
    gpg::fastvector_n<SpatialEntry*,20> entries;
    if (db) db->QueryLine(from,to,flags,entries);
    CopyOwners(entries,entities);
}

bool IntersectEntitySegment(Entity& entity,gpg::Vector3 from,gpg::Vector3 to,SpatialSegmentHit& hit) {
    auto* primitive=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    CollisionHit contact{};
    if (!primitive || !primitive->IntersectSegment(from,to,contact)) return false;
    hit={&entity,contact.position,contact.distance};
    return true;
}

bool IntersectEntityPrimitive(Entity& entity,const CColPrimitiveBase& shape,SpatialHit& hit) {
    auto* primitive=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    if (!primitive || !primitive->IntersectPrimitive(shape,hit.value)) return false;
    hit.entity=&entity;
    return true;
}

void BuildOccupancy::QuerySegment(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,
                                  gpg::fastvector<SpatialSegmentHit>& hits) const {
    gpg::fastvector_n<Entity*,20> candidates;
    QueryLine(from,to,flags,candidates);
    hits.ResetStorage();
    for (auto* entity:candidates) {
        SpatialSegmentHit hit{};
        if (entity && IntersectEntitySegment(*entity,from,to,hit))
            hits.InsertRange(hits.end(),&hit,&hit+1);
    }
}

void BuildOccupancy::QueryRadius(const gpg::Vector3& center,float radius,unsigned flags,Hits& hits) const {
    const float square=radius*radius;
    gpg::AxisAlignedBox bounds{{center.x-radius,-10000,center.z-radius},
                                {center.x+radius,10000,center.z+radius}};
    gpg::fastvector_n<Entity*,20> candidates;
    QueryArea(SpatialArea::FromBox(bounds),flags,candidates);
    hits.ResetStorage();
    for (auto* entity:candidates) {
        if (!entity) continue;
        const auto& point=entity->mVariable.mTransform28.position;
        float x=point.x-center.x,z=point.z-center.z;
        if (x*x+z*z<square) {
            SpatialHit hit{0,entity,0};
            hits.InsertRange(hits.end(),&hit,&hit+1);
        }
    }
}
} // namespace Moho
