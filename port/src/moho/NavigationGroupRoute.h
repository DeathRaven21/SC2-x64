#pragma once
#include "NavigationAgent.h"

namespace Moho {
void ClearGroupRoute(NavigationGroup&);                                       // 0xb3cf50
bool SetGroupRoute(NavigationGroup&,std::shared_ptr<NavigationRoute>);        // 0xb3d0e0
void ResetGroupRoute(NavigationGroup&);                                       // 0xb3cfa0
void ActivateGroupRoute(NavigationGroup&);                                    // 0xb3ceb0
void ActivateGroupRoute(NavigationGroup&,std::shared_ptr<NavigationRoute>);  // 0xb3ce50
void SetGroupSlots(NavigationGroup&,bool active);                            // 0xb3d4b0
} // namespace Moho
