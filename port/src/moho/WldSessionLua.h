#pragma once
#include "LuaBinder.h"
#include "SessionPhase.h"
#include <functional>
#include <memory>
#include <vector>

namespace Moho {
class IClientManager;
class SessionLaunchQueue;
class WldSession;
class UserOrderContext;
class LuaObject;
struct SessionRestartData;

struct WldSessionLua {
    struct View {
        IClientManager* clients=nullptr;
        bool present=false,replay=false,hasArmy=false,restrictSpeed=false;
        UserOrderContext* orders=nullptr;
        const SessionRestartData* start=nullptr;
        const LuaObject* scenario=nullptr;
        bool allowObservers=false;
    };
    WldSessionLua(SessionPhase& state,SessionLaunchQueue& queue) : phase(state),launches(queue) {}
    WldSessionLua(SessionPhase&,SessionLaunchQueue&,WldSession&);
    SessionPhase& phase;
    SessionLaunchQueue& launches;
    // Both the player and the client manager can change between callbacks.
    std::function<View()> current;
    View Current() const { return current ? current():View{}; }
    std::function<void()> clearMenus;
    std::function<bool()> blockPause;
    void ClearMenus() const { if (clearMenus) clearMenus(); }                  // 0xa8ce50
    bool PauseBlocked() const { return blockPause && blockPause(); }           // 0xa8ce60
    void Register(lua_State*);
    static const LuaBinding status[15];
    static const LuaBinding bindings[8];
};

struct WldSessionBindings {
    WldSessionBindings(LuaInitGroups&,WldSessionLua&);
private:
    CScrLuaBinder mLaunch,mClients,mEject,mChat,mLoading,mPlaying,mGet,mSet;
    std::vector<std::unique_ptr<CScrLuaBinder>> mStatus;
};
} // namespace Moho
