#pragma once
#include "ConstructionCatalog.h"
#include <array>
#include <string>

namespace Moho {
class UserFrameReceiver;
struct WorldOrderServices;
}

namespace Moho::ui {
namespace construction {
bool CanUpgrade(const UserUnit&,const std::string& name);                      // 0xab7ed0
struct Item {
    RUnitBlueprint* blueprint=nullptr;
    const char* domain=nullptr;
    bool module=false,acquired=false,pending=false;
};
struct Strip {
    std::array<Item,10> items{};
    unsigned count=0,offset=0;
    bool Previous() const { return offset!=0; }
    bool Next() const { return count>offset+items.size(); }
};
Strip BuildStrip(UserOrderContext&,const std::vector<UserUnit*>&,ConstructionTab,unsigned); // 0xbd2a90

struct Group {
    RUnitBlueprint* blueprint;
    int count,last;
    bool red;
};
std::vector<Group> ProductionGroups(UserUnit&);                                    // 0xbd7672
} // namespace construction
class Scene;
class ScenePainter;
struct Element;

// Bind to one pc_construction scene. Update it with the player's current
// selection before picking controls and drawing it through ScenePainter.
class ConstructionBar {
public:
    enum class Kind {
        None,ConstructUnit,ConstructionTabSelect,ContextQueueAction,
        RepeatQueue,PauseConstruction,StripNavigatePrevious,StripNavigateNext,SelectCargo
    };
    struct Action {
        Kind kind=Kind::None;
        unsigned index=0;                  // suffix in the PC layout, starting at 1
        RUnitBlueprint* blueprint=nullptr;
        int commandId=-1;
        const Element* control=nullptr;
    };
    bool Update(Scene&,ScenePainter&,UserOrderContext&,float elapsed=0);
    bool Update(Scene&,ScenePainter&,UserOrderContext&,const UserFrameReceiver*,
                WorldOrderServices*,float elapsed=0);
    bool Update(Scene&,ScenePainter&,UserOrderContext&,const UserFrameReceiver*,
                WorldOrderServices*,float elapsed,Scene* top);
    bool ActivateCargo(UserOrderContext&,const Action&,const UserFrameReceiver&,
                       WorldOrderServices&);
    Action Hover(int x,int y) const;
    Action Hit(int x,int y) const;
    bool PickTab(unsigned index);
    bool Scroll(int delta);
    unsigned SelectedTab() const { return selected; }
    const auto& Slots() const { return slots; }
    const auto& Queue() const { return queue; }
    unsigned BuilderId() const { return builder; }
private:
    unsigned builder=~0u,selected=0,offset=0,count=0;
    ConstructionTabs tabs{};
    bool storageRefreshed=false;
    std::array<Action,10> slots{};
    std::array<Action,13> queue{};
    std::array<Action,7> controls{};
};
} // namespace Moho::ui
