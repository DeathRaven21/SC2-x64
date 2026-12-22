#include "NavigationPaths.h"
#include "NavigationPathSlots.h"
#include "NavigationDirections.h"
#include "PathSearch.h"
#include "DrawMath.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
using State=NavigationRouteState;
using Cell=SOCellPos;
bool Same(Cell a,Cell b) { return a.x==b.x && a.z==b.z; }
float DistanceSquared(Cell a,Cell b) {
    float x=float(a.x-b.x),z=float(a.z-b.z);
    return x*x+z*z;
}
bool InArea(const State& request,const PathGrid& costs) {                     // 0xb4caa0
    if (!InPathInterior(costs,request.mGoalCell)) return false;
    for (auto& entry:request.mStarts)
        if (!InPathInterior(costs,entry.second.mCell)) return false;
    return true;
}
bool CoversStarts(State& request,const PathGrid& directions) {                // 0xb4c970
    auto known=[&](Cell cell) {
        return directions.Contains(cell) && (directions.At(cell)&16);
    };
    if (!directions.data || !known(request.mGoalCell)) return false;
    for (auto& [id,start]:request.mStarts) {
        if (!known(start.mCell)) {
            start.mCost=0xffff;
            return false;
        }
        auto d=draw::Sqrt(DistanceSquared(start.mCell,request.mGoalCell));
        start.mCost=std::uint16_t(unsigned(d));
    }
    return true;
}
void Publish(State& s) {
    s.mDirections=s.mPreviousDirections;
    s.mRequested=s.mGoalCell;
    s.mFlags18|=16;
}
} // namespace

void NavigationPaths::InitializeSolvers() {
    if (!mWaves.empty()) return;
    if (mGrids.costs.empty() || !mGrids.costs[0])
        throw std::logic_error("navigation solver requires cost layer zero");
    for (unsigned i=0;i<10;++i) {
        auto wave=std::make_unique<NavigationWave>();
        wave->Reset();
        wave->Resize(*mGrids.costs[0]);
        detail::InsertIdleWave(mIdle,mIdle.size(),wave.get());
        mWaves.push_back(std::move(wave));
    }
}

bool NavigationPaths::InsertSolver(unsigned id,NavigationWave* wave) {
    if (!detail::ClaimPathSlot(mSlots,mFreeSlots,id)) return false;
    auto tail=mSlots[0].prev;
    mSlots[id]={wave,0,tail};
    mSlots[tail].next=id;
    mSlots[0].prev=id;
    return true;
}

void NavigationPaths::Acquire(State& s) {
    if (!s.mSolverId) {
        InitializeSolvers();
        if (mIdle.empty()) throw std::logic_error("navigation solver pool exhausted");
        auto id=mFreeSlots.empty() ? unsigned(mSlots.size()):mFreeSlots.front();
        auto* wave=mIdle.back();
        if (!InsertSolver(id,wave)) throw std::logic_error("duplicate navigation solver");
        mIdle.pop_back();
        wave->mId=s.mSolverId=id;                                             // 0xb511e0
    }
    auto& wave=*mSlots[s.mSolverId].wave;
    wave.Reset();
    s.mField=&wave.mField;
}

void NavigationPaths::Release(State& s) {
    if (!HasSolver(s.mSolverId)) return;
    auto& slot=mSlots[s.mSolverId];
    detail::InsertIdleWave(mIdle,mIdle.size(),slot.wave);                     // 0xb4fa80
    mSlots[slot.prev].next=slot.next;                                        // 0xb4f8a0
    mSlots[slot.next].prev=slot.prev;
    slot={};
    mFreeSlots.push_back(s.mSolverId);
    s.mSolverId=0;s.mField=nullptr;
}

void NavigationPaths::Drop(PlannedRoute& route) {
    if (route.mPath.use_count()!=1) return;
    auto& s=route.State();
    Release(s);
    if (s.mDirectionStorage) --mDirectionCount;
}

void NavigationPaths::PrepareDirections(State& s) {
    if (!s.mDirectionStorage) {
        s.mDirectionStorage=std::make_shared<NavigationDirections>();
        s.mDirectionStorage->id=++mDirectionCount;
    }
    auto& dir=*s.mDirectionStorage;
    dir.flags=std::uint8_t((dir.flags&~1u)|(s.mFlags18>>7));
    s.mPreviousFlags=dir.flags;
    s.mPreviousDirections=&dir.grid;
}

PlannedRoute* NavigationPaths::Reusable(PlannedRoute& request) {
    auto& s=request.State();
    float radius=s.mReuseRadius;
    for (unsigned id:mOrder) {
        auto* other=Route(id);
        if (!other || other->mAlias || other->mPath==request.mPath) continue;
        auto& candidate=other->State();
        if ((radius==1 || candidate.mReuseRadius==1) &&
            (!Same(s.mGoalCell,candidate.mGoalCell) || candidate.mReuseRadius>1)) continue;
        bool local=candidate.mFlags18&0x80;
        auto* costs=candidate.mActiveCosts;
        if (!local && costs!=s.mActiveCosts) continue;
        if (DistanceSquared(s.mGoalCell,candidate.mGoalCell)>radius*radius ||
            s.mRegion!=candidate.mRegion) continue;
        if (local && (!costs || !InArea(s,*costs))) continue;
        if (candidate.mFlags18&s.mFlags18&1) {
            if (s.mActiveCosts && !RouteLineBlocked(*s.mActiveCosts,s.mGoalCell,candidate.mGoalCell)) return other;
        } else if ((candidate.mFlags18&16) && candidate.mPreviousDirections &&
                   CoversStarts(s,*candidate.mPreviousDirections)) {
            return other;
        }
    }
    return nullptr;
}

bool NavigationPaths::Begin(PlannedRoute& request) {
    EstimateRouteWork(request);
    auto& initial=request.State();
    if (ActiveCount()>=(initial.mEstimate>40000?5u:10u) || initial.mStarts.empty()) return false;
    for (auto& entry:initial.mStarts) entry.second.mCost=0xffff;
    request.mAlias=false;
    if (initial.mReuseRadius && mReuse) {
        if (auto* other=Reusable(request)) {
            for (auto& [id,start]:initial.mStarts) AddRouteStart(*other,id,start.mCell,false);
            Drop(request);
            request.mPath=other->mPath;
            request.mAlias=true;
            if (!(request.State().mFlags18&0x40)) return false;
        }
    }
    auto& s=request.State();
    s.mFlags18=std::uint8_t((s.mFlags18&0xa5)|1);
    PrepareDirections(s);
    Acquire(s);
    SetRouteDelay(request,std::uint8_t(std::min(ActiveCount()-1,10u)));
    return true;
}

void NavigationPaths::Advance(PlannedRoute& request,int budget) {
    if ((request.State().mFlags18&0x40) && !Begin(request)) return;
    auto& s=request.State();
    auto& flags=s.mFlags18;
    if (s.mRemainingTicks) --s.mRemainingTicks;
    if (!(flags&1)) {
        if (s.mRemainingTicks) return;
        Publish(s);
        flags=std::uint8_t((flags&~0x40u)|((flags&0x20)<<1));
    } else {
        if (budget<=0 || !s.mSolverId) return;
        auto& wave=*mSlots[s.mSolverId].wave;
        if (!wave.Solve(request,budget)) return;
        flags=std::uint8_t((flags&~3u)|((wave.mField.flags>>1)&2));
        wave.CheckStarts(request);
        auto& dir=*s.mDirectionStorage;
        auto& grid=wave.mField.grid;
        if (flags&0x80) dir.Resize(s.mGoalCell,grid.width,grid.height,grid.origin);
        else dir.Resize(s.mGoalCell,wave.mLow,wave.mHigh);
        dir.Build(wave,s.mGoalCell);
        s.mPreviousFlags=dir.flags;
        flags&=~16u;
        if (!s.mRemainingTicks) {
            Publish(s);
            if (flags&0x20) flags|=0x40;
        }
    }
    if (!(flags&0x40)) Release(s);
}
} // namespace Moho
