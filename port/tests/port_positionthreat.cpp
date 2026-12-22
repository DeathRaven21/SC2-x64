#include "aicondthreat_host.h"
#include "positionthreat_fixture.h"
#include "../src/moho/PositionSort.h"
#include "../src/moho/GameSort.h"

namespace positionthreat {
struct Native : aicondthreat::Native {
    PositionQuery& query=brain.NewPositionQuery();
    int Value(Point a,Point b,bool path,int type,int ring) {
        if (path) return map.ThreatBetween(Position(a),Position(b),true,EThreatType(type));
        return map.ThreatAt(Position(b),ring,true,EThreatType(type));
    }
    void Begin(const std::vector<Point>& v) {
        query.Reset();
        for (auto p:v) query.mCandidates.push_back(Position(p));
    }
    void Add(Rule r) {
        auto bound=r.minimum ? PositionQuery::Bound::Minimum:PositionQuery::Bound::Maximum;
        if (r.path) query.ThreatBetween(Position(r.origin),bound,r.threshold,EThreatType(r.type));
        else query.ThreatAt(bound,r.threshold,EThreatType(r.type),r.ring);
    }
    void Order(int type,int ring,bool high,bool heap) {
        auto order=high ? PositionQuery::Compare::Greater:PositionQuery::Compare::Less;
        auto& v=query.mCandidates;
        if (!heap) query.SortThreat(order,EThreatType(type),ring);
        else GameSort(v.begin(),v.end(),0,position_sort::Threat{map,EThreatType(type),ring,order});
        for (auto& p:v) std::printf(" %u",U(p.y));
    }
    Point First() { auto p=query.First();return {p.x,p.y,p.z}; }
};
} // namespace positionthreat

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return positionthreat::Cases<positionthreat::Native>(argc,argv);
}
