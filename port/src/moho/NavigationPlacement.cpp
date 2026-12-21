#include "NavigationAgent.h"
#include "CommandGroups.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <climits>
#include <cstdlib>

namespace Moho {
namespace {
bool Same(SOCellPos a,SOCellPos b) { return a.x==b.x && a.z==b.z; }

float Adjustment(std::int16_t old,float p,int delta) {
    if (delta>0) return float(old)-p+.001f;
    if (delta<0) return float(old+1)-p-.001f;
    return 0;
}

SCoordsVec2 Forward(float angle) {
    auto a=gpg::LoadX87(angle);
    return {float(draw::Sine(a)),float(draw::Cosine(a))};
}
} // namespace

std::uint8_t PathDirectionIndex(SCoordsVec2 d) {
    if (d.z>.5f) {
        if (d.x>.33f) return d.x>.66f ? 6:7;
        if (d.x<-.33f) return d.x<-.66f ? 10:9;
        return 8;
    }
    if (d.z<-.5f) {
        if (d.x>.33f) return d.x>.66f ? 2:1;
        if (d.x<-.33f) return d.x<-.66f ? 14:15;
        return 0;
    }
    if (d.z>.33f) return d.x>0 ? 5:11;
    if (d.z<-.33f) return d.x>0 ? 3:13;
    return d.x>0 ? 4:12;
}

void NavigationGroup::UpdateLeader(const gpg::Vector3& p) {
    auto cell=TruncatedCell(p);
    if (Same(cell,mLeaderCell)) return;
    mLeaderPosition={p.x,gpg::LoadX87(p.z)};
    mLeaderCell=cell;
    auto dir=Forward(mHeading);
    float r=mForwardDistance<5.f ? mForwardDistance*4.f : mForwardDistance;
    mForwardPoint={mLeaderPosition.x+dir.x*r,mLeaderPosition.z+dir.z*r};
}

void NavigationAgent::StorePosition(gpg::Vector3 p) {
    mPositionFlags|=1;
    mPosition=p;
    mCell=TruncatedCell(p);
    if (!Same(mCell,mPreviousCell)) mPositionFlags|=2;
}

void NavigationAgent::SetPosition(gpg::Vector3 p,bool preservePrevious) {
    if (p.x!=mPosition.x || p.z!=mPosition.z || p.y!=mPosition.y)
        StorePosition(p);
    if (auto g=mGroup.lock();g && g->mLeader==this && !(g->mPlacementFlags&1))
        g->UpdateLeader(mPosition);
    if (!preservePrevious) mPreviousCell=mCell;
    mPositionFlags|=2;
    RecheckCell(true);
    mPositionFlags|=2;
    if (mIndex) mIndex->Move(*this,{gpg::LoadX87(mPosition.x),gpg::LoadX87(mPosition.z)});
    mUnknownA9=0;
}

void NavigationAgent::SetFacing(SCoordsVec2 d) {
    mUnknown24=0;
    mDirection={gpg::LoadX87(d.x),gpg::LoadX87(d.z)};
    NormalizePathDirection(mDirection);
    mFacingX=gpg::LoadX87(mDirection.x);
    mFacingZ=gpg::LoadX87(mDirection.z);
    mHeading=mCurrentHeading=float(draw::Atan2(mFacingX,mFacingZ));
    mUnknown56=16;
}

void NavigationAgent::StoreDirection(SCoordsVec2 d) {
    mDirection={gpg::LoadX87(d.x),gpg::LoadX87(d.z)};
    mCurrentHeading=float(draw::Atan2(mDirection.x,mDirection.z));
}

void NavigationAgent::StoreHeading(float radians) {
    mDirection=Forward(radians);
    mCurrentHeading=radians;
}

void NavigationAgent::SetHeading(float radians) {
    mUnknown24=0;
    StoreHeading(radians);
    mHeading=mCurrentHeading;
    mFacingX=gpg::LoadX87(mDirection.x);
    mFacingZ=gpg::LoadX87(mDirection.z);
    mUnknown56=16;
}

std::shared_ptr<NavigationRoute> NavigationAgent::ActiveRoute() const {
    for (auto& r:mRoutes)
        if (r && r->State().mDirections) return r;
    return {};
}

bool NavigationAgent::RecheckCell(bool placement) {
    if (!(mPositionFlags&2) && !(mFlagsA8&1)) return false;
    const auto route=ActiveRoute();
    auto* grid=route ? route->State().mActiveCosts : mCosts;
    if ((mFlagsA0&1) || !grid || !grid->ContainsInterior(mCell)) {
        mFlagsA8&=~1u;
        mUnknownA9=0;
        return false;
    }
    auto dx=std::int16_t(mPreviousCell.x-mCell.x);
    auto dz=std::int16_t(mPreviousCell.z-mCell.z);
    // These accesses in 0xb454b0 use linear offsets. A correction can
    // temporarily cross a row boundary after a new grid clamps the agent.
    auto cost=grid->LinearAt(mCell);
    PathSearch search(*grid);
    bool crossed=false;
    if (cost<254) {
        if (!placement) {
            crossed=mRegions && !SamePathRegion(*mRegions,mCell,mPreviousCell);
            if (!crossed && std::abs(dx)+std::abs(dz)>1)
                crossed=search.LineBlocked(mPreviousCell,mCell,254,INT_MAX,0);
        }
        if (!crossed) {
            mFlagsA8&=~1u;
            mPreviousCell=mCell;
            if (mUnknownA9) --mUnknownA9;
            return false;
        }
    }

    mUnknownDC=0;
    if (cost==254 && route) route->CheckBlockage(mCell);
    const float x=Adjustment(mPreviousCell.x,mPosition.x,dx);
    const float z=Adjustment(mPreviousCell.z,mPosition.z,dz);
    SOCellPos lower{-1,-1};
    bool back=!Same(mPreviousCell,mCell) && grid->LinearAt(mPreviousCell)<254;
    if (back || search.LowerCost(lower,mCell)) {
        mCorrection=back ? SCoordsVec2{x,z} :
            SCoordsVec2{lower.x-mPosition.x,lower.z-mPosition.z};
        bool ahead=!back && mDirection.z*mCorrection.z+mCorrection.x*mDirection.x>0;
        if (back || !(mFlagsA8&1) || ahead) {
            auto d=mCorrection;
            NormalizePathDirection(d);
            mFacingX=ahead ? (mDirection.x+d.x)*.5f:d.x;
            mFacingZ=ahead ? (mDirection.z+d.z)*.5f:d.z;
            mUnknown56=PathDirectionIndex({mFacingX,mFacingZ});
        }
    }
    mFlagsA8|=1;
    mUnknownA9=cost==255 ? 3:2;

    // Try a single axis first. A region or line crossing forces both
    // corrections even when the first axis alone reaches an open cell.
    auto adjustX=[&] { StorePosition({mPosition.x+x,mPosition.y,mPosition.z}); };
    auto adjustZ=[&] { StorePosition({mPosition.x,mPosition.y,mPosition.z+z}); };
    if (grid->LinearAt({mCell.x,std::int16_t(mCell.z+dz)})>=254) {
        adjustX();
        if (dz && (crossed || grid->LinearAt(mCell)>=254)) adjustZ();
    } else {
        adjustZ();
        if (dx && (crossed || grid->LinearAt(mCell)>=254)) adjustX();
    }
    if (grid->LinearAt(mCell)<254) mPreviousCell=mCell;
    else if (grid->LinearAt(mPreviousCell)>=254)
        search.Nearest(mPreviousCell,mPreviousCell,{-1,-1},254,20);
    return true;
}
} // namespace Moho
