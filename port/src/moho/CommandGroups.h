#pragma once
#include "SimulationCoords.h"
#include <memory>
#include <stdexcept>
#include <vector>

namespace Moho {
class Unit;
class CUnitCommand;
class NavigationGroup;
class NavigationAgent;
class NavigationRoute;
struct PathGrid;

// Sim +0x930 owns live groups. The manager creates a group before its
// participants join and detaches singletons from their old group.
class NavigationGroupPlanner {
public:
    virtual ~NavigationGroupPlanner()=default;
    virtual std::weak_ptr<NavigationGroup> CreateGroup() {                     // 0xb429d0
        throw std::logic_error("navigation group creation not configured");
    }
    virtual void LeaveGroup(NavigationAgent&) {                                // 0xb379e0
        throw std::logic_error("navigation group removal not configured");
    }
    virtual void Tick(float seconds) {                                        // 0xb42330
        (void)seconds;
        throw std::logic_error("navigation tick not configured");
    }
    virtual void ChangeAgentLayer(NavigationAgent&,unsigned) {                 // 0xb41a00
        throw std::logic_error("navigation layer index not configured");
    }
    virtual std::shared_ptr<NavigationRoute> RequestRoute(
        EPathMoveType,SOCellPos,SCoordsVec2,float) {                           // 0xb4dcd0
        throw std::logic_error("navigation route manager not configured");
    }
};

SOCellPos ClampPathCell(const PathGrid&,SOCellPos);                            // 0xb54a70
bool SamePathRegion(const PathGrid&,SOCellPos& origin,SOCellPos& goal);        // 0xb583f0
void ResizeCommandParticipants(std::vector<Unit*>&,std::size_t count);         // 0x7f5ee0
void LeaveCommandGroup(Unit&);                                               // 0x798ef0
void FormCommandGroups(Unit&,CUnitCommand&);                                  // 0x7f3b30
} // namespace Moho
