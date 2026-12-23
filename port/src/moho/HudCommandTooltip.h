#pragma once
#include "HudCommandCost.h"
#include "LuaObject.h"

namespace Moho::ui {
struct Element;
class Scene;

// The normal controls take their order from the action string. Extra
// controls use the assigned command or the blueprint of the slotted ability.
struct HudCommandTooltip {
    struct Source {
        std::string command;
        const RAbilityBlueprint* ability=nullptr;
        bool activated=false,cannon=false;
        const RUnitBlueprint* first=nullptr;
        unsigned count=0;
        const SEconValue* balance=nullptr;
    };
    LuaObject orders,keys;
    HudCommandCost stock;
    std::function<unsigned(const char*)> color;
    void Enter(Scene*,bool requested,const Element*,const std::string& action,const Source&); // 0xbccce0
    bool CommandEnter(Scene* panel,bool requested,const Element* sender,
                      const std::string& action,const Source& input) {          // 0xbcec10
        Enter(panel,requested,sender,action,input);
        return true;
    }
};
} // namespace Moho::ui
