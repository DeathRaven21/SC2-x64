#pragma once
#include "SimulationEnums.h"
#include "PositionList.h"
#include "gpg/Geometry.h"
#include "gpg/RType.h"
#include <functional>
#include <string>
#include <vector>

namespace Moho {
class CAiBrain;
class CommandLine;
class RUnitBlueprint;
struct EntityCategory;

// Owned by a brain and reused between strategic construction queries.
// Searching stops at the first candidate accepted by every filter.
class PositionQuery {
public:
    using Point=gpg::Vector3;
    using Predicate=std::function<bool(const Point&)>;
    explicit PositionQuery(CAiBrain* brain) : mBrain(brain) {}                 // 0x856110
    explicit PositionQuery(CAiBrain& brain) : PositionQuery(&brain) {}
    virtual gpg::RType* GetClass() const { return gpg::RTYPE_Of<PositionQuery>(); }
    virtual gpg::RRef GetDerivedObjectRef() { return {this,GetClass()}; }
    virtual ~PositionQuery()=default;                                         // 0x856190

    void Reset();                                                             // 0x856210
    void SetCandidates(const std::vector<Point>& p) { AssignPositions(mCandidates,p); } // 0x857c90
    enum class Compare { Greater,Less };
    void SortNearest(Point);                                                  // 0x856260
    void SortPathDistance(Point,const std::string& graph);                     // 0x8562a0
    void SortFarthest(Point);                                                 // 0x856470
    void SortThreat(Compare,EThreatType,int ring);                            // 0x8564b0, 0x856500
    void Add(Predicate);                                                      // 0x8565f0
    enum class Bound { Minimum,Maximum };
    void ThreatAt(Bound,int threshold,EThreatType,int ring);                   // 0x8566d0, 0x8567f0
    void ThreatBetween(Point,Bound,int threshold,EThreatType);                // 0x856900, 0x856a20
    void UnitCount(Compare,int limit,const EntityCategory&,float radius,EAlliance); // 0x856fe0, 0x857230
    void Buildable(const RUnitBlueprint&,int margin,const CommandLine* args=nullptr); // 0x856b30
    void AvoidDeposits(const RUnitBlueprint&);                                // 0x856ce0
    void AvoidOrigin(Point,const RUnitBlueprint&);                            // 0x856ec0
    void Within(Point,float radius);                                          // 0x857380
    void Outside(Point,float radius);                                         // 0x8574c0
    void Reachable(Point,EPathMoveType);                                      // 0x8576f0
    const Point& First();                                                     // 0x856550

    Point mResult{};                                                         // +0x04
    std::vector<Point> mCandidates;                                           // +0x10
    std::vector<Predicate> mFilters;                                          // +0x20
    CAiBrain* mBrain;                                                         // +0x30
};
} // namespace Moho
