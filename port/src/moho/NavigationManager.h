#pragma once
#include "NavigationIndex.h"
#include "NavigationPaths.h"
#include <deque>

namespace Moho {
class Unit;
class NavigationDebugCommands;
class NavigationManager : public NavigationPlanner {
public:
    NavigationManager();                                                      // 0xb41770
    ~NavigationManager() override;                                            // 0xb41830
    NavigationAgent& CreateAgent(SCoordsVec2 point,SCoordsVec2 direction,Unit* unit);
    NavigationAgent& CreateAgent(SCoordsVec2 point,SCoordsVec2 direction);     // 0xb42950
    bool RemoveAgent(NavigationAgent*);                                        // 0xb41990
    void ClearAgents();                                                       // 0xb418c0
    NavigationAgent* Agent(unsigned) const;
    std::weak_ptr<NavigationGroup> CreateGroup() override;                     // 0xb41af0
    void Tick(float seconds) override;                                       // 0xb42330
    bool RemoveGroup(unsigned);                                               // 0xb41c20
    void LeaveGroup(NavigationAgent&) override;                                // 0xb379e0
    float SlotCushion() const;
    float SlotGridSize() const;
    void SetSlotCushion(float);                                               // 0xb42b00
    void SetSlotGridSize(float);                                              // 0xb42b40
    NavigationPaths& Paths() { return mPaths; }
    std::shared_ptr<NavigationRoute> RequestRoute(EPathMoveType type,SOCellPos start,
                                                   SCoordsVec2 goal,float delay) override {
        return mPaths.Request(type,start,goal,delay);
    }
    void AddCosts(gpg::Rect2i grid,std::uint8_t* costs) const;                  // 0xb427c0
    const std::vector<unsigned>& AgentOrder() const { return mAgentOrder; }
    const std::vector<unsigned>& GroupOrder() const { return mGroupOrder; }
private:
    friend class NavigationDebugCommands;
    friend class GpNavConsole;
    void SelectDebugAgent(NavigationDebugCommands&,NavigationAgent*);
    friend class RDebugGpNav;
    NavigationGroup& SlotDefaults();
    std::vector<std::unique_ptr<NavigationAgent>> mAgents;
    std::vector<std::shared_ptr<NavigationGroup>> mGroups;
    std::deque<unsigned> mFreeAgents,mFreeGroups;
    std::vector<unsigned> mAgentOrder,mGroupOrder;
    NavigationPaths mPaths{*this};
};
} // namespace Moho
