#include "StructureObstacle.h"
#include "AiBuilder.h"
#include "CommandEdits.h"
#include "EntityDB.h"
#include "PathObstacles.h"
#include "PathSearch.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"
#include <climits>

namespace Moho {
namespace {
SOCellPos TruncatePosition(gpg::Vector3 pos) {
    auto cell=[](float f) { return std::int16_t(f>=-0x1p31f && f<0x1p31f ? int(f):INT_MIN); };
    return {cell(pos.x),cell(pos.z)};
}

void RedirectBuilders(EntityDB& entities,const PathGrid& grid,gpg::Rect2i area,
                      SOCellPos low,SOCellPos high) {
    PathSearch search(grid);
    for (auto& entry:entities.Units()) {
        auto* unit=entry.second ? entry.second->AsUnit():nullptr;
        if (!unit || unit->HasUnitMotion() || !unit->mBuilder) continue;
        auto& builder=*unit->mBuilder;
        auto prev=TruncatePosition(unit->GetPosition());
        const int n=builder.Size();
        for (int i=0;i<n;++i) {
            auto* cmd=builder.At(i);
            if (!cmd) continue;
            auto pos=cmd->mTarget.Position(false);
            auto next=TruncatePosition(pos);
            if (gpg::Contains(area,next.x,next.z) &&
                search.Redirect(next,prev,low,high,100,20)) {
                pos.x=float(next.x);
                pos.z=float(next.z);
                SetCommandTarget(*cmd,SCommandTarget(pos));
            }
            // Even a failed search may have changed next to a clamped cell.
            prev=next;
        }
    }
}
} // namespace

bool ApplyStructureObstacle(Sim& sim,REntityBlueprint& bp,gpg::Rect2i area) {
    auto* unit=bp.AsUnit();
    if (!unit || bp.Query10() || area.x1<=area.x0 || area.y1<=area.y0) return false;
    auto* paths=sim.mPathGrids;
    if (!paths || !paths->obstacles) return false;
    SOCellPos low{std::int16_t(area.x0),std::int16_t(area.y0)};
    SOCellPos high{std::int16_t(area.x1),std::int16_t(area.y1)};
    int dx=int(unsigned(area.x1)-unsigned(area.x0)),dz=int(unsigned(area.y1)-unsigned(area.y0));
    if (!paths->obstacles->Add(low,dx,dz,unit->mNavigation.mCostStamp,sim.mGroupPlanner))
        return false;
    try {
        if (sim.mEntities && !paths->costs.empty() && paths->costs.front())
            RedirectBuilders(*sim.mEntities,*paths->costs.front(),area,low,high);
    } catch (...) {
        paths->obstacles->Remove(low);
        throw;
    }
    return true;
}

bool ApplyStructureObstacle(Sim& sim,REntityBlueprint& bp,SOCellPos cell) {
    return ApplyStructureObstacle(sim,bp,bp.mFootprint.Bounds(cell));
}
bool HasStructureObstacle(const Sim& sim,SOCellPos cell) {
    auto* paths=sim.mPathGrids;
    return paths && paths->obstacles && paths->obstacles->Contains(cell);
}
bool RemoveStructureObstacle(Sim& sim,SOCellPos cell) {
    auto* paths=sim.mPathGrids;
    return paths && paths->obstacles && paths->obstacles->Remove(cell);
}
bool RemoveStructureObstacle(Sim& sim,int x,int z) {
    return RemoveStructureObstacle(sim,{std::int16_t(x),std::int16_t(z)});
}
} // namespace Moho
