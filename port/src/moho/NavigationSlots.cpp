#include "NavigationLayout.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <climits>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Vec=SCoordsVec2;
using Slot=NavigationGroupSlot;

int Truncate(float x) {
    return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN;
}

void Position(const NavigationGroup& group,Slot& slot) {
    auto local=slot.mOffset;
    auto& s=group.mState;
    if (s.mUnknown68!=0) local.x+=s.mUnknown68;
    auto v=RotateFormationOffset(local,s.mHeading);
    slot.mGoal={group.mLeaderPosition.x+v.x,group.mLeaderPosition.z+v.z};
}

SOCellPos Cell(Vec v) {
    return TruncatedCell({v.x,0,v.z});
}

void ClampRetry(Vec& v,const PathGrid& grid) {
    float left=grid.origin.x,top=grid.origin.z;
    float right=float(grid.origin.x+grid.width-2),bottom=float(grid.origin.z+grid.height-2);
    if (v.x<left) v.x=left;
    else if (v.x>right) v.x=right;
    if (v.z<top) v.z=top;
    else if (float(Truncate(v.z))>bottom) v.z=bottom;
}

bool Changed(Vec v,SOCellPos old) {
    return std::fabs(float(old.x)-v.x)>5.f || std::fabs(float(old.z)-v.z)>5.f;
}
} // namespace

gpg::Vector3 RotateFormationPoint(gpg::Vector3 p,Vec pivot,float angle) {
    float x=p.x-pivot.x,z=p.y-pivot.z;
    float cs=float(draw::Cosine(angle)),sn=float(draw::Sine(angle));
    return {cs*x-sn*z+pivot.x,cs*z+sn*x+pivot.z,0};
}

SCoordsVec2 RotateFormationOffset(Vec v,float heading) {
    auto angle=gpg::LoadX87(heading);
    float sn=float(draw::Sine(angle)),cs=float(draw::Cosine(angle));
    return {v.z*sn+v.x*cs,-(v.x*sn)+v.z*cs};
}

bool TestFormationSlot(const NavigationGroup& group,Slot& slot) {
    Position(group,slot);
    auto* grid=group.mState.mCosts;
    auto p=Cell(slot.mGoal);
    return !grid || (InPathInterior(*grid,p) && grid->At(p)<254);
}

bool RepackFormationSlots(NavigationGroup& group,bool force) {
    auto& s=group.mState;
    if (!s.mCosts || s.mOrder.empty()) return false;
    auto& grid=*s.mCosts;
    PathSearch search(grid);
    constexpr float inf=std::numeric_limits<float>::infinity();                 // 0x108f1a0, 0x108f1c0
    Vec low{inf,inf},high{-inf,-inf};
    bool any=false,blocked=false;
    for (std::size_t i=0;i<s.mOrder.size();++i) {
        auto& slot=s.mSlots[s.mOrder[i]];
        Position(group,slot);
        ClampFormationPosition(grid,slot.mGoal);
        SOCellPos end;
        auto v=slot.mOffset;
        if (search.BeforeBlock(end,group.mLeaderCell,Cell(slot.mGoal),s.mLimit)) {
            slot.mFlags35&=~1u;
            blocked=true;
            // Skip the rest of this wing until its row, sign or ordering changes.
            while (i+1<s.mOrder.size()) {
                auto& next=s.mSlots[s.mOrder[i+1]];
                auto x=next.mOffset.x;
                if ((x>0)!=(v.x>0) || next.mOffset.z!=v.z || (v.x>0 ? x<v.x : x>v.x)) break;
                next.mFlags35&=~1u;
                ++i;
            }
        } else {
            slot.mFlags35|=1;
            any=true;
            if (v.x<low.x) low.x=v.x;
            if (v.z<low.z) low.z=v.z;
            if (v.x>high.x) high.x=v.x;
            if (v.z>high.z) high.z=v.z;
        }
    }
    if (!blocked || force) {
        if (!any) return false;
    } else if (!Changed(low,s.mSlotMin) && !Changed(high,s.mSlotMax)) return false;

    s.mSlotMin=Cell(low);
    s.mSlotMax=Cell(high);
    if (!blocked) return false;
    float step=s.mUnknown50*2.f,dz=-step;
    int attempts=Truncate(group.mUnknown58*2.f*s.mUnknown54);
    float x=0,z=dz;
    bool reversed=false,placed=false;
    for (auto i:s.mOrder) {
        auto& slot=s.mSlots[i];
        slot.mUnknown14={gpg::LoadX87(slot.mOffset.x),gpg::LoadX87(slot.mOffset.z)};
        if (TestFormationSlot(group,slot)) {
            slot.mFlags35|=1;
            continue;
        }
        slot.mFlags35&=~1u;
        for (int j=0;j<attempts;++j) {
            slot.mUnknown14={x+low.x,z+low.z};
            // The retry stores the new offset at +0x14 but tests the original
            // +0x0c position. It also clamps the two axes differently.
            Position(group,slot);
            ClampRetry(slot.mGoal,grid);
            x+=step;
            if (slot.mUnknown14.x>=high.x) { x=0;z+=dz; }
            if (!search.LineBlocked(group.mLeaderCell,Cell(slot.mGoal),s.mLimit,INT_MAX,0)) {
                slot.mFlags35|=1;
                placed=true;
                if (slot.mUnknown14.x>high.x) high.x=slot.mUnknown14.x;
                break;
            }
            if (j==attempts-1 && !reversed) {
                dz=-dz;x=0;z=dz;
                reversed=true;
                j=-1;
            }
        }
    }
    return placed;
}
} // namespace Moho
