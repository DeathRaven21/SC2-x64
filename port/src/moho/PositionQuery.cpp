#include "PositionQuery.h"
#include "AiBrainSkirmishState.h"
#include "AiMarker.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "GameSort.h"
#include "NavigationGoal.h"
#include "PositionFilters.h"
#include "PositionSort.h"
#include "Sim.h"
#include <stdexcept>

namespace Moho {
namespace {
float DistanceSq(const gpg::Vector3& p,const gpg::Vector3& center) {
    float x=p.x-center.x,z=p.z-center.z;
    return z*z+x*x;
}
} // namespace

void CAiBrain::StartPositionQuery() {
    auto& query=mSkirmish->mPositionQuery;
    if (!query) query=std::make_unique<PositionQuery>(*this);
}

PositionQuery& CAiBrain::NewPositionQuery() {
    StartPositionQuery();
    auto& query=*mSkirmish->mPositionQuery;
    query.Reset();
    return query;
}

void PositionQuery::Reset() {
    // The previous result survives until the next search.
    mCandidates.clear();
    mFilters.clear();
}

bool position_sort::Distance::operator()(const Point& a,const Point& b) const {
    auto left=DistanceSq(a,origin),right=DistanceSq(b,origin);
    return farthest ? left>right:left<right;
}

void PositionQuery::SortNearest(Point center) {
    GameSort(mCandidates.begin(),mCandidates.end(),int(mCandidates.size()),
             position_sort::Distance{center,false});
}

void PositionQuery::SortFarthest(Point center) {
    GameSort(mCandidates.begin(),mCandidates.end(),int(mCandidates.size()),
             position_sort::Distance{center,true});
}

position_sort::PathCost::PathCost(const AiMarkerUtility& utility,const std::string& name,Point origin)
    : graphs(utility),graph(name),start(utility.NearestNode(graph,origin)) {}

bool position_sort::PathCost::operator()(const Point& a,const Point& b) const {
    // FindPath leaves search state in the graph nodes. Reuse the local path
    // buffer and visit both targets in comparison order, even for a tie.
    std::vector<Point> path;
    float left,right;
    graphs.FindPath(graph,path,left,start,graphs.NearestNode(graph,a),nullptr,THREATTYPE_Overall);
    graphs.FindPath(graph,path,right,start,graphs.NearestNode(graph,b),nullptr,THREATTYPE_Overall);
    return left<right;
}

void PositionQuery::SortPathDistance(Point origin,const std::string& graph) {
    if (!mBrain || !mBrain->mSim || !mBrain->mSim->mGraphs)
        throw std::logic_error("missing position query graph utility");
    GameSort(mCandidates.begin(),mCandidates.end(),int(mCandidates.size()),
             position_sort::PathCost{*mBrain->mSim->mGraphs,graph,origin});
}

void PositionQuery::Add(Predicate predicate) {
    InsertPositionFilter(mFilters,mFilters.size(),predicate);
}

void PositionQuery::Within(Point center,float radius) {
    Add([center,radius](const Point& p) { return !(DistanceSq(p,center)>radius*radius); });
}

void PositionQuery::Outside(Point center,float radius) {
    Add([center,radius](const Point& p) { return !(DistanceSq(p,center)<radius*radius); });
}

void PositionQuery::Reachable(Point origin,EPathMoveType type) {
    Add([brain=mBrain,origin,type](const Point& p) {
        if (type==PMT_Invalid) return false;
        if (type==PMT_Air) return true;
        return brain->mSim && PathConnected(*brain->mSim,type,TruncatedCell(p),TruncatedCell(origin));
    });
}

const PositionQuery::Point& PositionQuery::First() {
    for (const auto& point:mCandidates) {
        bool accept=true;
        for (const auto& filter:mFilters) {
            if (!filter(point)) { accept=false; break; }
        }
        if (accept) return mResult=point;
    }
    return mResult={};
}
} // namespace Moho
