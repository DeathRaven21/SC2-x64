#pragma once
#include "NavigationAgent.h"
#include "CommandPath.h"

namespace Moho {
struct NavigationCostField {
    PathGrid grid;                                                            // +0x34
    const std::uint8_t* packedCosts=nullptr;                                  // three bytes per cell
    std::uint8_t flags=0;                                                     // +0x58
};

float BrakingSpeed(float distance,float brake);                               // 0xb47190
bool RouteNeedsRefresh(const NavigationRoute&);                              // 0xb4e5c0
void SetRoutePriority(NavigationRoute&,bool);                                 // 0xb4e380
bool AddRouteStart(NavigationRoute&,std::uint32_t id,SOCellPos,bool adjust);  // 0xb4ad90
bool UpdateRouteStart(NavigationRoute&,std::uint32_t id,SOCellPos);           // 0xb4ae80
void RefreshAgentRoute(NavigationAgent&);                                    // 0xb47340
bool NearestRouteCell(const PathGrid&,SOCellPos& result,SOCellPos);           // 0xb56cf0
bool SetRouteGoal(NavigationRoute&,SCoordsVec2,SOCellPos& start,bool adjust); // 0xb4a920
bool RetargetRoute(NavigationRoute&,SCoordsVec2,SOCellPos& start);            // 0xb4ab80
bool RecheckRouteGoal(NavigationRoute&);                                      // 0xb4ac00
bool RouteLineBlocked(const PathGrid&,SOCellPos a,SOCellPos b);               // 0xb4a570
void CropRouteCosts(NavigationRoute&,SOCellPos a,SOCellPos b,std::int16_t margin); // 0xb4b300
void CropRouteBounds(NavigationRoute&,SOCellPos low,SOCellPos high,std::int16_t margin); // 0xb4b110
void RestoreFullRouteCosts(NavigationRouteState&);
bool CanUseRoute(const NavigationRoute&,SOCellPos);                           // 0xb4b390
void EstimateRouteWork(NavigationRoute&);                                     // 0xb4b4e0
void SetRouteDelay(NavigationRoute&,std::uint8_t extra);                      // 0xb4b450
SOCellPos FirstRouteStart(const NavigationRoute&);                            // 0xb4e730
unsigned RouteDirectionId(const NavigationRoute&);                             // 0xb4e780
SOCellPos RouteStart(const NavigationRoute&,std::uint32_t id);                // 0xb4b560
bool ApplyRoute(NavigationAgent&,std::shared_ptr<NavigationRoute>);             // 0xb365c0
bool TryReuseRoute(NavigationAgent&,EPathMoveType,SCoordsVec2);               // 0xb36840
} // namespace Moho
