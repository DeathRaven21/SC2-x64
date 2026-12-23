#pragma once
#include "ConstructionController.h"

namespace Moho::ui {
// An input binding borrows the player and the construction scene. Blueprint
// payloads stay pointer-sized, separate from the widget's 32-bit userData.
struct ConstructionInput {
    ConstructionController& panel;
    UserOrderContext& client;
    ConstructionController::Presentation presentation;
    ConstructionController::RadialView radial;
    construction::BuildFeedback feedback;
    WorldOrderServices* services=nullptr;
    WorldCamera* camera=nullptr;
    std::function<void()> start;                                             // 0xbe0920

    std::function<unsigned(const char*)> color;
    std::function<void(Element&)> showTip;
    RUnitBlueprint* hovered=nullptr;                                           // construction +0x88

    ConstructionInput(ConstructionController& owner,UserOrderContext& orders)
        : panel(owner),client(orders) {}
    bool Dispatch(ConstructionAction,Element&,const MauiEvent&);
    bool Button(const MauiEvent&);                                             // 0xbda810
    void RefreshQueue();                                                      // 0xbd6c40 controller
    void Update();
    bool Select(Element&);                                                    // 0xbdae30
    bool Deselect();                                                          // 0xbdb3c0
    void RefreshCosts();                                                      // 0xbd7ba0 controller
    bool Build(Element&,RUnitBlueprint*,const MauiEvent&);                     // 0xbda9b0
};
} // namespace Moho::ui
