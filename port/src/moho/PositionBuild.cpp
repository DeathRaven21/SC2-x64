#include "PositionQuery.h"
#include "CAiBrain.h"
#include "Sim.h"
#include "SimResources.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"

namespace Moho {
void PositionQuery::UnitCount(Compare op,int limit,const EntityCategory& category,float radius,EAlliance side) {
    // The category passed by the planner can be temporary. Preserve its
    // bit set when the predicate is queued.
    Add([brain=mBrain,op,limit,category,radius,side](const Point& p) {
        auto count=brain->GetNumUnitsAroundPoint(category,p,radius,side);
        return op==Compare::Greater ? count>limit:count<limit;
    });
}

void PositionQuery::Buildable(const RUnitBlueprint& bp,int margin,const CommandLine* args) {
    Add([brain=mBrain,&bp,margin,args](const Point& p) {
        return brain->CanBuildStructureAt(p,bp,ALLIANCE_Enemy,margin,args);
    });
}

void PositionQuery::AvoidDeposits(const RUnitBlueprint& bp) {
    Add([brain=mBrain,&bp](const Point& p) {
        if (!brain->mSim || !brain->mSim->mResources) return false;
        auto skirt=bp.SkirtBounds({p.x,p.z});
        for (const auto& deposit:brain->mSim->mResources->Deposits()) {
            auto& a=deposit.area;
            if (gpg::Overlaps(skirt,{float(a.x0),float(a.y0),float(a.x1),float(a.y1)})) return false;
        }
        return true;
    });
}

void PositionQuery::AvoidOrigin(Point origin,const RUnitBlueprint& bp) {
    Add([origin,&bp](const Point& p) {
        auto& fp=bp.mFootprint;
        auto cell=SOCellPos::FromCenter({origin.x,origin.z},fp.mSizeX,fp.mSizeZ);
        // The extra cell extends only the upper two edges.
        float x=float(cell.x),z=float(cell.z);
        gpg::Rect2f blocked{x,z,x+(fp.mSizeX+1.f),z+(fp.mSizeZ+1.f)};
        return !gpg::Overlaps(bp.SkirtBounds({p.x,p.z}),blocked);
    });
}
} // namespace Moho
