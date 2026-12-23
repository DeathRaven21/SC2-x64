#pragma once
#include "HudController.h"

class GameSessionManager;
namespace Moho {
class UserOrderContext;
namespace ui {
struct ConstructionInput;
class ResearchScene;

// Routes releases on the world layer. The active panels and player
// session must outlive these bindings.
struct HudButtons {
    HudController& hud;
    HudPanel& objectives;
    ConstructionInput* construction=nullptr;
    std::function<void(bool)> menu;
    std::function<GameSessionManager*()> current;
    std::function<void()> toggleScoreboard;
    std::function<bool(bool)> station;
    std::function<void()> openResearch;

    HudButtons(HudController& h,HudPanel& o):hud(h),objectives(o) {}
    void BindResearch(ResearchScene&,UserOrderContext&);
    bool Handle(const MauiEvent&) const;                                      // 0xbe0ce0
};
} // namespace ui
} // namespace Moho
