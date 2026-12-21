#pragma once
#include "SimSession.h"

namespace Moho {
struct LaunchInfoLoad;
struct SimInit;
class SimBoot;
class RRuleGameRulesImpl;

// Supply the terrain and map options as for a new game. The simulation
// archive, instead of launch-time armies, owns the restored army graph.
void LaunchSavedGame(SimBoot&,LaunchInfoLoad&,RRuleGameRulesImpl&,const SimInit&,
                     const SimSessionOptions& = {});                          // 0x873a03
} // namespace Moho
