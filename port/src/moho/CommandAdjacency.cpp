#include "CommandAdjacency.h"
#include "AiTransport.h"
#include "BuildOccupancy.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "Unit.h"
#include <cmath>

namespace Moho {
bool EntityWithinMap(const Entity& entity,float margin,bool fullMap) {
    auto* map=entity.mSim ? entity.mSim->mMap:nullptr;
    return map && WithinMap(*map,entity.mVariable.mTransform28.position,margin,fullMap);
}

bool AdjacentSkirts(const Unit* a,const Unit* b) {
    if (!a || !b || a->IsDead() || b->IsDead()) return false;
    auto left=UnitSkirtBounds(*a),right=UnitSkirtBounds(*b);
    auto near=[](float a0,float a1,float b0,float b1) {
        return std::fabs(a0-b1)<1.f || std::fabs(a1-b0)<1.f;
    };
    auto nested=[](float a0,float a1,float b0,float b1) {
        return (a0>=b0 && a1<=b1) || (b0>=a0 && b1<=a1);
    };
    // Once the X edges qualify the original returns the Z containment
    // test immediately, even if the other two edges are also close.
    if (near(left.x0,left.x1,right.x0,right.x1))
        return nested(left.y0,left.y1,right.y0,right.y1);
    return near(left.y0,left.y1,right.y0,right.y1) &&
           nested(left.x0,left.x1,right.x0,right.x1);
}

UnitSet AdjacentStructures(const Unit& source) {
    UnitSet result;
    gpg::fastvector_n<SpatialHit,10> hits;
    source.mSim->mOccupancy->QuerySphere({source.GetPosition(),20.f},0x100,hits);
    for (auto& hit:hits) {
        auto* other=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!other || other->IsDead() || other->HasUnitMotion() ||
            other->mArmy!=source.mArmy || other==&source ||
            other->mVariable.mLayer!=source.mVariable.mLayer) continue;
        if (AdjacentSkirts(&source,other)) result.Insert(other);
    }
    return result;
}

Unit* CurrentStagingPlatform(const Unit& unit) {
    auto* carrier=unit.mUnit77C.Get();
    if (!carrier || carrier->IsDead() || !carrier->mTransport ||
        !carrier->mTransport->UseCommandGoal()) return nullptr;
    return carrier;
}
} // namespace Moho
