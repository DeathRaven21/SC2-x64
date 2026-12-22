#pragma once
#include "PositionQuery.h"
#include <string>

namespace Moho {
class CInfluenceMap;
class AiMarkerUtility;

namespace position_sort {
using Point=PositionQuery::Point;
struct Distance {
    Point origin;
    bool farthest;
    bool operator()(const Point& a,const Point& b) const;                     // 0x855d30, 0x855f70
};
struct Threat {
    const CInfluenceMap& map;
    EThreatType type;
    int ring;
    PositionQuery::Compare order;
    bool operator()(const Point& a,const Point& b) const;                     // 0x856000, 0x8560a0
};
struct PathCost {
    const AiMarkerUtility& graphs;
    std::string graph,start;
    PathCost(const AiMarkerUtility&,const std::string&,Point);                 // 0x855d90
    bool operator()(const Point& a,const Point& b) const;                     // 0x855e60
};
} // namespace position_sort
} // namespace Moho
