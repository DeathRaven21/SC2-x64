#include "UnitVisibility.h"
#include "BoundsTree.h"
#include "EntityBlueprint.h"

namespace Moho::draw {
void UnitVisibility::Set(UnitQueue::Object object,const VTransform& previous,const VTransform& current,
                         const REntityBlueprint* entity,float fadeDistance) {
    auto* mesh=object.mesh;
    if (!mesh) return;
    const auto& primary=mesh->PrimaryModel();
    if (!primary || !object.blueprint || object.blueprint->mLODs.empty()) {
        Remove(*mesh);
        return;
    }
    auto& slot=models[mesh];
    auto cutoff=object.blueprint->mLODs.back().mLODCutoff;
    float order=cutoff>0 ? cutoff+fadeDistance : -1.f;
    bool created=!slot.spatial.Attached() || slot.object.blueprint!=object.blueprint ||
                 slot.object.animated!=object.animated || slot.geometry.lock()!=primary;
    if (created) {
        slot.geometry=primary;
        slot.spatial.Detach();
        slot.spatial.Attach(tree,&slot,0x800);                                // 0x9e0430
        slot.spatial.SetOrder(order);
        slot.cullScale={1,1,1};
    } else if (slot.order!=order) slot.spatial.SetOrder(order);
    slot.order=order;
    slot.object=object;
    auto scale=mesh->Scale();
    // 0xaabfcc. A static scale change alone does not submit a new pair of
    // transforms. This also applies to actors outside the preceding view.
    if (created || !slot.motion.SameEndpoints(previous,current))
        slot.motion.SetTransforms(mesh->tick,previous,current,*primary,scale,slot.cullScale,&slot.spatial);
    if (!entity) return;
    gpg::Vector3 factors{entity->mCullVolumeScaleX,entity->mCullVolumeScaleY,entity->mCullVolumeScaleZ};
    if (!CompareVectorBytes(factors,slot.cullScale)) return;                   // 0xaac2b0
    slot.cullScale=factors;
    slot.motion.SetTransforms(mesh->tick,previous,current,*primary,scale,factors,&slot.spatial);
    slot.spatial.Refit();                                                     // 0xaab110
}

std::vector<UnitQueue::Object> UnitVisibility::Query(const Camera& camera) const {
    gpg::fastvector_n<void*,100> found;
    tree.QueryView(0xf00,camera,nullptr,found);
    std::vector<UnitQueue::Object> objects;
    objects.reserve(found.size());
    for (auto* p:found) objects.push_back(static_cast<const Entry*>(p)->object);
    return objects;
}

void UnitVisibility::Build(UnitQueue& queue,const Camera& camera,unsigned tick,float fraction,unsigned pass,
                           float waterHeight,const TerrainLights* lights) const { // 0x9e1c40
    auto objects=Query(camera);
    for (auto& object:objects) {
        object.mesh->tick=tick;
        object.mesh->fraction=fraction;
    }
    queue.Build(objects,pass,waterHeight,lights);
}
} // namespace Moho::draw
