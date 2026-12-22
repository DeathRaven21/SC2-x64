#pragma once
#include "PlacementOverlay.h"
#include "PlacementQueue.h"
#include "PlacementVectors.h"
#include "PrefetchSet.h"
#include "BoundsReflect.h"

namespace Moho {
class RMeshBlueprint;
class RScmResource;
struct CommandGhostResources;
namespace draw {
class MeshInstance;

// The cursor and the pending-order list have different lifetimes. Changing
// placement mode empties the cursor models while the queue follows orders.
struct PlacementCache {
    UserOrderContext& orders;
    const RMeshBlueprint* mesh=nullptr;
    PlacementHandles<MeshInstance> models;
    PlacementTypes types;
    PlacementQueue<MeshInstance> queued;
    WorldOrderEvent::Kind mode=WorldOrderEvent::None;
    gpg::Vector3 start=InvalidVector3f(),end=start;
    bool waiting=false,graphOpen=false;
    PlacementState state=PlacementState::Valid;
    CPrefetchSet pending;
    PlacementHandles<RScmResource> retained;

    explicit PlacementCache(UserOrderContext& o):orders(o) {}                 // 0xa51360
    ~PlacementCache() { Clear(); }                                            // 0xa514d0
    void Clear();                                                             // 0xa54180
    void Append(CommandGhostResources&,unsigned tick,const RUnitBlueprint&);   // 0xa537e0
    void Replace(CommandGhostResources&,unsigned tick,std::size_t index,
                 const RUnitBlueprint&);                                       // 0xa53930
    void UpdateQueued(CommandGhostResources&,unsigned tick);                    // 0xa52660
    void SetGraphOpen(bool);

    // 0xa515f0. The renderer can begin requests in one frame and continue
    // with the retained models once all tickets report ready.
    bool Begin(const WorldOrderEvent&,CommandGhostResources&,unsigned tick);
    bool Fetch(ResourceFactoryHost&);
    void Place(const WorldOrderEvent&,const UIBuildDragger&,BuildPreview&,
               CommandGhostResources&,unsigned tick,bool templated,std::vector<BuildGhost>&);
};
} // namespace draw
} // namespace Moho
