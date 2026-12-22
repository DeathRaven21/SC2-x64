#include "NavigationPaths.h"
#include "NavigationPathSlots.h"
#include "NavigationGoal.h"
#include "NavigationPathLayer.h"
#include "NavigationWave.h"
#include "PathObstacles.h"
#include "PathSearch.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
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
        ResizePathLayers(layers,i+1);
        views[i]=&layer->grid;
        layers[i]=std::move(layer);
    }
    return layers[i]?layers[i]->bytes.data():nullptr;
}
} // namespace

void RestoreFullRouteCosts(NavigationRouteState& s) {
    if (s.mCostLayer && s.mActiveCosts!=s.mCosts && &s.mCostLayer->grid==s.mActiveCosts) {
        auto source=s.mCostLayer->source;
        s.mCostLayer=std::move(source);
    }
    s.mActiveCosts=s.mCosts;
}

void CropRouteBounds(NavigationRoute& route,SOCellPos low,SOCellPos high,std::int16_t margin) {
    auto& s=route.State();
    auto* grid=s.mCosts;
    if (!grid || !grid->data || !grid->width || !grid->height) return;
    auto lower=[margin](std::int16_t x,std::int16_t bound) {
        return std::int16_t(std::max(0,std::min(x,bound)-margin));
    };
    auto upper=[margin](std::int16_t x,std::int16_t bound,std::uint16_t dimension) {
        return std::min(std::int16_t(dimension),std::int16_t(std::max(x,bound)+margin));
    };
    low=ClampToPathGrid(*grid,{lower(low.x,s.mMin.x),lower(low.z,s.mMin.z)});
    high=ClampToPathGrid(*grid,{upper(high.x,s.mMax.x,grid->width),upper(high.z,s.mMax.z,grid->height)});
    if (low.x>high.x || low.z>high.z) return;
    auto w=std::uint16_t(high.x-low.x+1),h=std::uint16_t(high.z-low.z+1);
    auto layer=std::make_shared<NavigationPathLayer>(w,h);
    layer->grid.origin=low;
    // 0xb54f20 copies only interior bytes and uses absolute source indices.
    if (w>2 && h>2) {
        if (low.x<0 || low.z<0 || high.x>grid->width || high.z>grid->height) return;
        for (int z=1;z<h-1;++z)
            std::memcpy(layer->bytes.data()+z*unsigned(w)+1,
                        grid->data+(z+low.z)*unsigned(grid->width)+low.x+1,w-2);
    }
    BlockBorder({w,h,layer->bytes.data()});
    if (s.mActiveCosts!=s.mCosts) RestoreFullRouteCosts(s);
    layer->source=s.mCostLayer;
    s.mCostLayer=std::move(layer);
    s.mActiveCosts=&s.mCostLayer->grid;
    s.mFlags18|=0x80;
}

void CropRouteCosts(NavigationRoute& route,SOCellPos a,SOCellPos b,std::int16_t margin) {
    CropRouteBounds(route,{std::min(a.x,b.x),std::min(a.z,b.z)},
                          {std::max(a.x,b.x),std::max(a.z,b.z)},margin);
}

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
    detail::ResetPathSlots(mRoutes,mFree);mOrder.clear();
    detail::ResetPathSlots(mSlots,mFreeSlots);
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
    if (!detail::ClaimPathSlot(mRoutes,mFree,id)) {
        id=mFree.empty()?unsigned(mRoutes.size()):mFree.front();
        if (!detail::ClaimPathSlot(mRoutes,mFree,id)) throw std::logic_error("duplicate route ID");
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
