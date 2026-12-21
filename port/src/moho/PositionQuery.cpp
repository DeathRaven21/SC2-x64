#include "PositionQuery.h"
#include "AiBrainSkirmishState.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "GameSort.h"
#include "NavigationGoal.h"
#include <utility>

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

void PositionQuery::SortNearest(Point center) {
    GameSort(mCandidates.begin(),mCandidates.end(),int(mCandidates.size()),
        [center](const Point& a,const Point& b) {
            return DistanceSq(a,center)<DistanceSq(b,center);
        });
}

void PositionQuery::Add(Predicate predicate) {
    mFilters.push_back(std::move(predicate));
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
