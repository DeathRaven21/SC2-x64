#pragma once
#include "LuaBinder.h"
#include "SessionPhase.h"
#include <functional>

namespace Moho {
class IClientManager;
class SessionLaunchQueue;
class WldSession;

struct WldSessionLua {
    struct View {
        IClientManager* clients=nullptr;
        bool present=false,replay=false,hasArmy=false,restrictSpeed=false;
    };
    WldSessionLua(SessionPhase& state,SessionLaunchQueue& queue) : phase(state),launches(queue) {}
    WldSessionLua(SessionPhase&,SessionLaunchQueue&,WldSession&);
    SessionPhase& phase;
    SessionLaunchQueue& launches;
    // Both the player and the client manager can change between callbacks.
    std::function<View()> current;
    View Current() const { return current ? current():View{}; }
    void Register(lua_State*);
    static const LuaBinding bindings[8];
};

struct WldSessionBindings {
    WldSessionBindings(LuaInitGroups&,WldSessionLua&);
private:
    CScrLuaBinder mLaunch,mClients,mEject,mChat,mLoading,mPlaying,mGet,mSet;
};
} // namespace Moho
