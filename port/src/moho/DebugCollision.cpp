#include "DebugCollision.h"
#include "DebugDraw.h"
#include "Entity.h"
#include "EntityDB.h"
#include "EntitySpatial.h"
#include "STIMap.h"
#include "Sim.h"

namespace Moho {
void RDebugCollision::Draw(Sim& sim) {
    auto& canvas=sim.PendingDraw();
    if (!sim.mEntities) return;
    // The listener walks the full entity map, including non-unit entries.
    for (const auto& entry:sim.mEntities->Entries()) {
        auto* entity=entry.second;
        auto* shape=entity && entity->mSpatial ? entity->mSpatial->collision.get():nullptr;
        if (!shape) continue;
        if (auto* box=shape->GetBox()) {
            if (!HasCoordinates(box->center)) continue;
            canvas.WireBox({box->center,{box->axis[0],box->axis[1],box->axis[2]},box->extent},0xff0000ff);
        } else if (auto* sphere=shape->GetSphere()) {
            if (HasCoordinates(sphere->center))
                canvas.Sphere(sphere->center,{0,1,0},sphere->radius);
        }
    }
}

void RegisterCollisionOverlay() {
    RegisterDebugOverlay<RDebugCollision>("RDebugCollision",".?AVRDebugCollision@Moho@@",
                                          "Collision","Display collision boxes for all units");
}
} // namespace Moho
