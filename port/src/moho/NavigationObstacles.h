#pragma once
#include "PathObstacles.h"

namespace Moho {
class NavigationAgent;
class NavigationPaths;
class NavigationRoute;

void DisplaceNavigationAgent(NavigationAgent&,SOCellPos center,SOCellPos low,SOCellPos high); // 0xb37600
void AppendRouteObstacle(NavigationRoute&,SOCellPos);                        // 0xb4a730, 0xb4e860

// After a stamp changes all layers, repair the moving units and then the
// manager's route requests. An obstacle can arrive without a group planner.
class NavigationObstacles final : public PathObstacleEvents {
public:
    explicit NavigationObstacles(NavigationPaths& paths) : mPaths(paths) {}
    void AdjustGroups(NavigationGroupPlanner&,SOCellPos,SOCellPos,SOCellPos) override;
    void AdjustAgents(SOCellPos,SOCellPos,SOCellPos) override;
private:
    NavigationPaths& mPaths;
};
} // namespace Moho
