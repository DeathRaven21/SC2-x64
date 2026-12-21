#include "NavigationGoal.h"
#include "CUnitCommand.h"
#include "NavigationAgent.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
const SFootprint* Entity::GetFootprint() const {
    auto* bp=mConstant.mBlueprint;
    if (!bp) return nullptr;
    return mVariable.mUnknown117 ? &bp->mAltFootprint : &bp->mFootprint;
}

SOCellPos TruncatedCell(const gpg::Vector3& p) {
    // CVTTSS2SI returns INT_MIN for an invalid input. Its low word is zero.
    auto component=[](float x) {
        return std::int16_t(x>=-0x1p31f && x<0x1p31f ? int(x) : 0);
    };
    return {component(p.x),component(p.z)};
}

SOCellPos CommandGoalCell(const CUnitCommand& command,const Unit& unit) {
    if (unit.mNavigationAgent) return TruncatedCell(command.mTarget.Position(false));
    auto& fp=*unit.GetFootprint();
    return FootprintCell(fp,command.mTarget.Position(false));
}

Vector2f NavigationGoal::PointFor(const Unit& unit) const {
    auto w=int(unsigned(area.x1)-unsigned(area.x0));
    auto h=int(unsigned(area.y1)-unsigned(area.y0));
    if (w<=1 && h<=1) return {float(area.x0),float(area.y0)};
    if (unit.mNavigationAgent && unit.mNavigationAgent->HasGroup()) {
        return {float(int(unsigned(w/2)+unsigned(area.x0))),
                float(int(unsigned(h/2)+unsigned(area.y0)))};
    }
    auto limit=[](float x,int lo,int hi) {
        return x<float(lo) ? float(lo) : (x>float(hi) ? float(hi) : x);
    };
    auto& p=unit.GetPosition();
    return {limit(p.x,area.x0,area.x1),limit(p.z,area.y0,area.y1)};
}

SOCellPos FootprintCell(const SFootprint& f,const gpg::Vector3& p) {
    return SOCellPos::FromCenter({p.x,p.z},f.mSizeX,f.mSizeZ);
}

gpg::Rect2f UnitSkirtBounds(const Unit& unit) {
    auto& p=unit.GetPosition();
    return unit.GetUnitBlueprint()->SkirtBounds({p.x,p.z});
}

bool WithinMap(const STIMap& map,const gpg::Vector3& p,float margin,bool fullMap) {
    if (fullMap) {
        if (p.x-margin<0 || p.z-margin<0) return false;
        // Upper edges are exclusive here. Both sums stay in the x87 stack.
        return !(double(p.x)+margin>=unsigned(map.Width())) &&
               !(double(p.z)+margin>=unsigned(map.Height()));
    }
    auto& r=map.PlayableArea();
    return !(p.x-margin<float(r.x0) || p.z-margin<float(r.y0) ||
             p.x+margin>float(r.x1) || p.z+margin>float(r.y1));
}
} // namespace Moho
