#pragma once
#include "LuaObject.h"
#include "UISceneDraw.h"

namespace Moho {
class UserOrderContext;
class UserFrameReceiver;
class UserUnit;
}

namespace Moho::ui {
class GameHud;
class HudTooltip;
class HoverBox;

// Registers ui_showconstructionttip once in the active console. Delayed
// until a player opens the UI so headless simulations need no UI services.
void RegisterTooltipSettings();

class HoverView {
public:
    HoverView(lua_State*,UserOrderContext&,UserFrameReceiver&,GameHud&);
    ~HoverView();
    void Resize(int width,int height);
    bool Load(int width,int height);
    // The unit card sits below hud_commands. Construction and other
    // tooltips sit above the main HUD. No unit is retained across frames.
    bool DrawUnitCard(PrimBatcher&,int x,int y,UserUnit* worldHover,bool worldFocused);
    bool DrawTooltip(PrimBatcher&);
    const std::string& Error() const;
    int VisibleGroup() const { return group; }
    bool TipVisible() const { return tip.visible; }
    Scene& TooltipScene() { return tip; }
    HudTooltip& Tooltip();
    HoverBox& Boxes();
    const Element* Find(const char* name) const;
private:
    lua_State* L;
    UserOrderContext& orders;
    UserFrameReceiver& frame;
    GameHud& hud;
    Scene hover,tip;
    LuaObject experience;
    int width=0,height=0,group=0;
    std::string error;
    bool Units(UserUnit*,bool thumbnail);
    bool Slot(int x,int y);
    struct Panels;
    std::unique_ptr<Panels> panels;
};
} // namespace Moho::ui
