#include "PositionQuery.h"
#include "CAiBrain.h"
#include "InfluenceMap.h"
#include "SimArmy.h"
#include <stdexcept>

namespace Moho {
namespace {
const CInfluenceMap& Map(const CAiBrain& brain) {
    auto* map=brain.mArmy ? brain.mArmy->GetInfluenceMap():nullptr;
    if (!map) throw std::logic_error("missing position query influence map");
    return *map;
}
bool Accept(PositionQuery::Bound bound,int threshold,int score) {
    return bound==PositionQuery::Bound::Minimum ? threshold<=score:threshold>=score;
}
} // namespace

void PositionQuery::ThreatAt(Bound bound,int threshold,EThreatType type,int ring) {
    Add([brain=mBrain,bound,threshold,type,ring](const Point& p) {
        return Accept(bound,threshold,Map(*brain).ThreatAt(p,ring,true,type,-1));
    });
}

void PositionQuery::ThreatBetween(Point from,Bound bound,int threshold,EThreatType type) {
    Add([brain=mBrain,from,bound,threshold,type](const Point& p) {
        return Accept(bound,threshold,Map(*brain).ThreatBetween(from,p,true,type,-1));
    });
}
} // namespace Moho
