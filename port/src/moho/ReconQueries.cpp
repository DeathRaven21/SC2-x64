#include "AiReconDB.h"
#include "EntitySpatial.h"
#include "ReconBlip.h"

namespace Moho {

// 0x67e5b0. Remembered contacts keep their own position when their source expires.
void IAiReconDB::CollectBlips(const gpg::Vector3& center,float radius,
                              gpg::fastvector<ReconBlip*>& out) const {
    const float limit=radius*radius;
    for (auto* blip:Blips()) {
        const auto& pos=blip->mPendingCoords.position;
        const float x=pos.x-center.x,z=pos.z-center.z,y=pos.y-center.y;
        if (x*x+z*z+y*y<=limit)
            out.InsertRange(out.end(),&blip,&blip+1);
    }
}

// 0x67e690. The box query uses the source's collision primitive.
void IAiReconDB::CollectBlips(const draw::Box3f& bounds,
                              gpg::fastvector<ReconBlip*>& out) const {
    float depth=0;
    for (auto* blip:Blips()) {
        auto* unit=blip->mSource.Get();
        if (!unit || !unit->mSpatial) continue;
        auto* shape=unit->mSpatial->collision.get();
        if (shape && shape->IntersectBox(bounds,depth))
            out.InsertRange(out.end(),&blip,&blip+1);
    }
}

} // namespace Moho
