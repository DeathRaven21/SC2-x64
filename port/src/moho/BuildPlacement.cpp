#include "BuildOccupancy.h"
#include "CommandPath.h"
#include "CommandGroups.h"
#include "EntitySpatial.h"
#include "NavigationGoal.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"

namespace Moho {
namespace {
bool Touches(const gpg::AxisAlignedBox& a,const gpg::AxisAlignedBox& b) {
    return !(a.low.x>b.high.x || b.low.x>a.high.x ||
             a.low.y>b.high.y || b.low.y>a.high.y ||
             a.low.z>b.high.z || b.low.z>a.high.z);
}
} // namespace

void BuildOccupancy::QueryBox(const gpg::AxisAlignedBox& box,unsigned flags,Entities& out) const {
    QueryArea(SpatialArea::FromBox(box),flags,out);
}

void BuildOccupancy::QueryEntity(Entity& source,unsigned flags,
                                 gpg::fastvector<SpatialEntityHit>& out) const {
    auto& spatial=source.mSpatial;
    if (!spatial || !spatial->collision) {
        out.ResetStorage();
        return;
    }
    gpg::fastvector_n<Entity*,20> candidates;
    QueryBox(spatial->bounds,flags,candidates);
    out.ResetStorage();
    SpatialEntityHit hit{&source,nullptr,0};
    for (auto* entity:candidates) {
        if (!entity || entity==&source || !entity->mSpatial) continue;
        auto& candidate=*entity->mSpatial;
        if (!Touches(spatial->bounds,candidate.bounds)) continue;
        if (!candidate.collision ||
            !candidate.collision->IntersectPrimitive(*spatial->collision,hit.value)) continue;
        hit.entity=entity;
        out.InsertRange(out.end(),&hit,&hit+1);
    }
}

void BuildOccupancy::QueryOrientedBox(const draw::Box3f& query,unsigned flags,Hits& out) const {
    const auto box=draw::Enclose(query);
    gpg::fastvector_n<Entity*,20> entities;
    QueryBox(box,flags,entities);
    out.ResetStorage();
    float depth=0;
    for (auto* e:entities) {
        if (!e || !e->mSpatial || !Touches(box,e->mSpatial->bounds)) continue;
        auto& shape=e->mSpatial->collision;
        if (!shape || !shape->IntersectBox(query,depth)) continue;
        SpatialHit hit{0,e,depth};
        out.InsertRange(out.end(),&hit,&hit+1);
    }
}

void BuildOccupancy::QuerySphere(const gpg::Sphere& query,unsigned flags,Hits& out) const {
    gpg::fastvector_n<Entity*,20> entities;
    QueryBox(draw::Enclose(query),flags,entities);
    out.ResetStorage();
    // A large query accepts the inner box immediately, including objects
    // with no collision primitive. This branch reuses the prior hit depth.
    bool large=query.radius>3.f;
    auto inner=draw::Enclose(gpg::Sphere{query.center,query.radius*.707f});
    float depth=0;
    for (auto* e:entities) {
        if (!e || !e->mSpatial) continue;
        auto& spatial=*e->mSpatial;
        if (!large || !Touches(inner,spatial.bounds)) {
            if (!spatial.collision || !spatial.collision->IntersectSphere(query,depth)) continue;
        }
        SpatialHit hit{0,e,depth};
        out.InsertRange(out.end(),&hit,&hit+1);
    }
}

void BuildOccupancy::QueryUnitBounds(const gpg::AxisAlignedBox& box,Hits& out) const {
    gpg::fastvector_n<Entity*,20> entities;
    QueryBox(box,0x100,entities);
    out.ResetStorage();
    for (auto* e:entities) {
        if (!e || !e->mSpatial || !Touches(box,e->mSpatial->bounds)) continue;
        SpatialHit hit{0,e,0};
        out.InsertRange(out.end(),&hit,&hit+1);
    }
}

bool BuildOccupancy::OverlapsSkirt(const gpg::Rect2f& area) const {
    gpg::fastvector_n<Entity*,20> entities;
    QueryArea(SpatialArea::FromRect(area),0x100,entities);
    for (auto* e:entities) {
        auto* u=e ? e->AsUnit():nullptr;
        if (!u || u->HasUnitMotion() || !u->GetUnitBlueprint()) continue;
        if (gpg::Overlaps(area,UnitSkirtBounds(*u))) return true;
    }
    return false;
}

bool BuildOccupancy::CanBuild(const RUnitBlueprint& bp,const SFootprint& fp,
        SCoordsVec2 point,const IResources& resources,BuildSite& out,
        bool allowWater,const CommandLine* options) const {
    if (!map.CanBuild(bp,fp,point,resources,out,allowWater,options)) return false;
    auto area=bp.mFootprint.Bounds(SCoordsVec2{out.position.x,out.position.z});
    if (!bp.Query10()) {
        // This second map query has its own output. A skirt collision
        // returns false while retaining the first query's terrain layers.
        BuildSite second{};
        if (!map.CanBuild(bp,fp,point,resources,second,allowWater,options)) return false;
        if (OverlapsSkirt(bp.SkirtBounds({second.position.x,second.position.z}))) return false;
    }
    if ((out.layers&3) && Any(ground,area)) out.layers&=~3;
    if ((out.layers&8) && Any(water,area)) out.layers&=~8;
    return out.layers!=0;
}

void BuildOccupancy::MarkFootprint(const SFootprint& fp,gpg::Rect2i area,bool occupied) const {
    if (fp.mOccupancyCaps&7) Fill(ground,area,occupied);
    if (fp.mOccupancyCaps&8) Fill(water,area,occupied);
    dirty=true;
}
void BuildOccupancy::MarkFootprint(const SFootprint& fp,SOCellPos cell,bool occupied) const {
    MarkFootprint(fp,fp.Bounds(cell),occupied);
}

bool PathGrid::Blocked(SOCellPos start,SOCellPos end) const {
    const auto a=ClampPathCell(*this,start),b=ClampPathCell(*this,end);
    int left=std::int16_t(a.x-origin.x),right=std::int16_t(b.x-origin.x);
    int top=std::int16_t(a.z-origin.z),bottom=std::int16_t(b.z-origin.z);
    if (left>=right || top>=bottom) return false;
    if (!data || left<0 || top<0 || right>width || bottom>height) return true;
    for (int z=top;z<bottom;++z)
        for (int x=left;x<right;++x)
            if (data[std::size_t(z)*width+x]>=0xfe) return true;
    return false;
}

bool PathClearForBuild(const Sim& sim,gpg::Rect2i area,bool water) {
    return PathClearForBuild(sim.mPathGrids,sim.mWaterChecks,area,water);
}

bool PathClearForBuild(const PathGrids* paths,bool waterChecks,gpg::Rect2i area,bool water) {
    auto type=water && waterChecks ? PMT_Land_Medium_Water_Surface:PMT_Land_Medium;
    auto* grid=paths ? paths->Costs(type):nullptr;
    SOCellPos a{std::int16_t(area.x0),std::int16_t(area.y0)};
    SOCellPos b{std::int16_t(area.x1),std::int16_t(area.y1)};
    return grid && grid->Contains(a) && grid->Contains(b) && !grid->Blocked(a,b);
}
} // namespace Moho
