#pragma once
#include "NavigationAgent.h"

namespace Moho {
bool DetachRouteStart(NavigationRoute&,std::uint32_t id);                     // 0xb4af70
void ClearNavigationRoutes(NavigationAgent&);                                // 0xb37190
void SetSteeringGoal(NavigationAgent&,SCoordsVec2);                           // 0xb363d0
void StopNavigationAgent(NavigationAgent&,bool success,bool abort);            // 0xb36a40
void FinishNavigationAgent(NavigationAgent&);                                // 0xb36a10
void CheckGoalDistance(NavigationAgent&);                                     // 0xb37510
bool LimitSteeringSpeed(SCoordsVec2&,float maximum);                         // 0xb36b90
void AddPointVelocity(const NavigationAgent&,SCoordsVec2& velocity,SCoordsVec2 point,bool away);
bool AdvanceNavigationAgent(NavigationAgent&,float dt);                        // 0xb36bf0
} // namespace Moho
