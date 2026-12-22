#pragma once
#include "UISceneTransitions.h"

namespace Moho {
// A frontend may own several simultaneous scenes. Each menu has its own
// typed action table and borrows controls until the corresponding removal.
template<class Action> struct FrontendMenuHost {
    bool controller=false;
    bool* navigation=nullptr;
    ui::Element* defaultFocus=nullptr;
    ui::SceneTransitions transitions;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,Action)> bind;
    std::function<void(ui::Element*)> focus;
    std::function<void(ui::Element&)> refresh;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(const char*)> backSound;
    std::function<void(bool)> frameUpdates,mainMenu;
};
} // namespace Moho
