#pragma once
#include "LuaBinder.h"
#include <functional>

namespace Moho::ui {
// The user VM survives changes to the panel and the local player. Resolve
// the active selection when the action runs.
struct HudFireBinding {
    explicit HudFireBinding(LuaInitGroups&,std::function<void()> cycle);
    std::function<void()> cycle;
private:
    CScrLuaBinder binder;
};
} // namespace Moho::ui
