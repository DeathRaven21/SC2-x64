#pragma once
#include "NavigationAgent.h"

namespace Moho {
void CheckContactGoal(NavigationAgent&,const NavigationAgent&,float radius);           // 0xb45360
void ResolveContact(NavigationAgent&,NavigationAgent&);                         // 0xb45990
} // namespace Moho
