#pragma once
#include <memory>

struct lua_State;

namespace Moho::ui {
struct Element;
class HudTooltip;
class SceneRuntime;

// Pointer events on the PC HUD use the same tooltip and timer as the
// controller. The loaded HUD elements and their Lua state outlive this input.
class HudTipInput {
public:
    HudTipInput(lua_State*,SceneRuntime*,HudTooltip&,int width,int height);
    ~HudTipInput();
    void Resize(int width,int height);
    void Update(Element* over,bool enabled,float elapsed);

private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace Moho::ui
