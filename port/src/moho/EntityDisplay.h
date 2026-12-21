#pragma once
#include "SimulationEnums.h"
#include <string>

namespace Moho {
class Entity;
class RResId;
struct ResourceFactoryHost;

// The mode for the owning player is distinct from that for allied armies.
void SetOwnerVisibility(Entity&,EVisibilityMode);                              // 0x75e4e0
void SetEnemyVisibility(Entity&,EVisibilityMode);                              // 0x75e530
void SetAllyVisibility(Entity&,EVisibilityMode);                               // 0x75e580
void SetNeutralVisibility(Entity&,EVisibilityMode);                            // 0x75e5d0
void RefreshEntityVisibility(Entity&);                                         // 0x75e620 and overrides
bool SetEntityTextureSet(Entity&,const std::string&);                          // 0x75fb90
void SetEntityStrategicUnderlay(Entity&,const RResId&,ResourceFactoryHost* =nullptr); // 0x761e60
} // namespace Moho
