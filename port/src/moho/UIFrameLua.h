#pragma once
#include "LuaBinder.h"
#include "SessionPhase.h"
#include <functional>

namespace Moho {
class UIConsole;

// The shell owns the application, session and root frames. No frame is
// copied between independent Lua roots.
struct UIFrameLua {
    UIFrameLua(UIConsole& owner,SessionPhase& session) : ui(owner),phase(session) {}
    UIConsole& ui;
    SessionPhase& phase;
    std::function<void()> exitApplication;                                     // wx application +0x44
    std::function<void(int,bool)> exitGame;                                    // 0xaf0080
    std::function<bool()> ready;                                               // controller +0x0c
    std::function<void(int)> clearFrame;                                       // controller +0x20

    int GetFrame(lua_State*) const;                                            // 0xa3e400
    int ClearFrame(lua_State*) const;                                          // 0xa3e500
    int GetNumRootFrames(lua_State*) const;                                    // 0xa3e580
    static const LuaBinding bindings[6];
    void Register(lua_State*);
};

struct UIFrameLuaBindings {
    UIFrameLuaBindings(LuaInitGroups&,UIFrameLua&);
private:
    CScrLuaBinder mApplication,mGame,mRestart,mGet,mClear,mCount;
};
} // namespace Moho
