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

    ConstructionInput(ConstructionController& owner,UserOrderContext& orders)
        : panel(owner),client(orders) {}
    bool Build(Element&,RUnitBlueprint*,const MauiEvent&);                     // 0xbda9b0
};
} // namespace Moho::ui
