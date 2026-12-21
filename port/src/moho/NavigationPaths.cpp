#include "NavigationPaths.h"
#include "NavigationGoal.h"
#include "NavigationWave.h"
#include "PathObstacles.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
struct NavigationPathLayer {
    std::vector<std::uint8_t> bytes;
    PathGrid grid;
    NavigationPathLayer(unsigned w,unsigned h)
        : bytes(std::size_t(w)*h),grid{std::uint16_t(w),std::uint16_t(h),{},bytes.data()} {}
};

namespace {
using LayerPtr=std::shared_ptr<NavigationPathLayer>;
std::uint8_t* EnsureLayer(std::vector<LayerPtr>& layers,std::vector<const PathGrid*>& views,
                          EPathMoveType type,unsigned w,unsigned h) {
    auto i=std::uint8_t(type);
    // Growing a sparse layer vector leaves holes. A subsequent lookup of
    // one of those holes returns null even if dimensions were supplied.
    if (i>=layers.size()) {
        if (w>65535 || h>65535) throw std::length_error("navigation grid dimensions");
        auto layer=std::make_shared<NavigationPathLayer>(w,h);
        views.resize(i+1);
        layers.resize(i+1);
        views[i]=&layer->grid;
        layers[i]=std::move(layer);
    }
    return layers[i]?layers[i]->bytes.data():nullptr;
}
} // namespace

NavigationPaths::NavigationPaths(NavigationGroupPlanner& planner)
    : mPlanner(planner),mRoutes(1) { mGrids.service=this; }
NavigationPaths::~NavigationPaths() { Clear(); }

void NavigationPaths::Clear() {
    for (auto id:mOrder) {
        auto& route=*mRoutes[id];
        route.mOwner=nullptr;
        route.State().mPlanner=nullptr;
        route.State().mSolverId=0;
        route.State().mField=nullptr;
    }
    mRoutes.resize(1);mFree.clear();mOrder.clear();
    mFreeSlots.clear();mSlots.resize(1);mSlots[0]={};
    mIdle.clear();mWaves.clear();mDirectionCount=0;
    mGrids={};mGrids.service=this;
    mCosts.clear();mRegions.clear();
}

std::uint8_t* NavigationPaths::CreateCosts(EPathMoveType type,unsigned w,unsigned h) {
    return EnsureLayer(mCosts,mGrids.costs,type,w,h);
}
std::uint8_t* NavigationPaths::CreateRegions(EPathMoveType type,unsigned w,unsigned h) {
    return EnsureLayer(mRegions,mGrids.regions,type,w,h);
}

void NavigationPaths::SetPriorityEnabled(bool enabled) {
    for (auto id:mOrder) {
        auto& s=mRoutes[id]->State();
        if (enabled && !mPriority && (s.mFlags18&0x20)) s.mFlags18|=0x40;
        s.mAllowPriority=enabled;
    }
    mPriority=enabled;
}

unsigned NavigationPaths::AllocateId(unsigned id) {
    if (id>=mRoutes.size()) {
        auto start=unsigned(mRoutes.size());
        mRoutes.resize(std::size_t(id)+1);
        for (;start<id;++start) mFree.push_back(start);
    } else if (id && !mRoutes[id]) {
        auto found=std::find(mFree.begin(),mFree.end(),id);
        if (found!=mFree.end()) mFree.erase(found);
    } else if (!mFree.empty()) {
        id=mFree.front();mFree.pop_front();
    } else {
        id=unsigned(mRoutes.size());
        mRoutes.emplace_back();
    }
    mOrder.push_back(id);
    return id;
}

std::shared_ptr<PlannedRoute> NavigationPaths::Create(EPathMoveType type,SCoordsVec2 goal,
                                                       float radius,unsigned requested) {
    auto route=std::make_shared<PlannedRoute>();
    auto& s=route->State();
    auto i=std::uint8_t(type);
    s.mType=EPathMoveType(i);
    s.mGoalCell=s.mMin=s.mMax=TruncatedCell({goal.x,0,goal.z});
    s.mGoal={gpg::LoadX87(goal.x),gpg::LoadX87(goal.z)};
    s.mFlags18=0x4d;
    s.mReuseRadius=std::uint8_t(radius>=-0x1p31f && radius<0x1p31f ? int(radius):0);
    if (i<mRegions.size()) s.mRegionLayer=mRegions[i];
    if (i<mCosts.size()) s.mCostLayer=mCosts[i];
    s.mRegions=mGrids.Regions(type);
    s.mActiveCosts=s.mCosts=mGrids.Costs(type);
    route->mOwner=this;s.mPlanner=&mPlanner;s.mAllowPriority=mPriority;
    route->mId=AllocateId(requested);
    mRoutes[route->mId]=route;
    return route;
}

std::shared_ptr<NavigationRoute> NavigationPaths::Request(EPathMoveType type,SOCellPos start,
                                                          SCoordsVec2 goal,float radius) {
    auto route=Create(type,goal,radius);
    // Failed requests remain in the manager until the next collection.
    if (!RetargetRoute(*route,goal,start)) return {};
    return route;
}

PlannedRoute* NavigationPaths::Route(unsigned id) const {
    return id<mRoutes.size()?mRoutes[id].get():nullptr;
}

void NavigationPaths::CollectUnused() { Visit(0,false); }
void NavigationPaths::Update(unsigned tick) { Visit(tick,true); }

void NavigationPaths::Visit(unsigned tick,bool advance) {
    // Each route receives the same budget, sampled before any work.
    int budget=int(ActiveCount())*40000;
    for (auto id:mOrder) {
        auto& route=mRoutes[id];
        if (route.use_count()==1) {
            Drop(*route);
            route.reset();
            mFree.push_back(id);
        } else {
            auto& s=route->State();
            if (advance && !s.mStarts.empty() && RouteNeedsRefresh(*route) && s.mLastTick!=tick) {
                s.mLastTick=tick;
                Advance(*route,budget);
            }
        }
    }
    mOrder.erase(std::remove_if(mOrder.begin(),mOrder.end(),
        [this](unsigned id) { return !mRoutes[id]; }),mOrder.end());
}

void PlannedRoute::CheckBlockage(SOCellPos cell) {
    if (!mOwner) return;
    auto* obstacles=mOwner->Grids().obstacles;
    if (!obstacles) return;
    for (auto origin:State().mObstacles) {
        if (!obstacles->Covers(origin,cell)) continue;
        State().mFlags18|=0x40;
        State().mObstacles.clear();
        return;
    }
}
} // namespace Moho
