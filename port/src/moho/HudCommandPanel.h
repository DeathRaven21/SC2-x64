#pragma once
#include "UISceneTransitions.h"
#include "UserOrder.h"

namespace Moho::ui {
// Command scenes use different focus and update paths for the mouse
// and controller layouts. The active UI session supplies their controls.
struct HudCommandPanel {
    using Refresh=std::function<void(const UserSelection&,bool)>;
    Scene* scene=nullptr;
    SceneTransitions transitions;
    bool requested=false,controller=false,hidden=false;
    bool retainFocus=false,retainMenu=false;
    Element* worldFocus=nullptr;
    std::function<void(Element*)> focus;
    std::function<void(bool)> world,input;
    std::function<void(const UserSelection&)> setup;
    Refresh common,abilities,controllerSlots;
    std::function<bool()> hasAbilities;

    void Show(SimConsoleContext&,bool);                                      // 0xbc3c30
    void Tick(SimConsoleContext&);                                           // 0xbc3de0
    void Selection(SimConsoleContext&,const UserSelection&);                  // 0xbc41a0
};
} // namespace Moho::ui
