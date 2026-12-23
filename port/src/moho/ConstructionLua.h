#pragma once
#include "LuaBinder.h"

namespace Moho::ui {
struct ConstructionInput;
class ConstructionBar;

// The script state can predate a match. Keep this context alive for the
// lifetime of the state and detach it before releasing the HUD or player.
struct ConstructionLuaHost {
    ConstructionInput* input=nullptr;
    ConstructionBar* bar=nullptr; // optional PC HUD override, otherwise input->panel.bar
};

class ConstructionBindings {
public:
    explicit ConstructionBindings(LuaInitGroups&,ConstructionLuaHost* host=nullptr);
private:
    CScrLuaBinder mQueue,mPause,mPauseAll,mUnpauseAll,mEnabled,mShowKeys,mSelect,mSelected,mBuild;
};
} // namespace Moho::ui
