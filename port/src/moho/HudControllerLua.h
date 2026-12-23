#pragma once
#include "LuaBinder.h"
#include "UserCommand.h"
#include <functional>

namespace Moho {
struct SimConsoleContext;
namespace ui {
class HudController;
class SceneRuntime;
struct HudCommandPanel;

// The Lua state may exist before a game is created. Reassign this context
// on entering the world and clear it before releasing the borrowed panels.
struct HudControllerLuaHost {
    HudController* hud=nullptr;
    SceneRuntime* scenes=nullptr;
    HudCommandPanel* commands=nullptr;
    SimConsoleContext* view=nullptr;
    std::function<bool()> active;
    std::function<void(const UserSelection&)> selection,construction,highlights;

    void SelectionChanged(const UserSelection&) const;                         // 0xbe1120
};

class HudControllerBindings {
public:
    explicit HudControllerBindings(LuaInitGroups&,HudControllerLuaHost* host=nullptr);
private:
    CScrLuaBinder mInit,mPost,mResearch,mClose,mCloseResearch,mSelection,mNIS,mLock,mRecall,mLoading,mTips;
};
} // namespace ui
} // namespace Moho
