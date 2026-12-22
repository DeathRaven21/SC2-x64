#pragma once
#include "Console.h"
#include "LuaBinder.h"
#include "ScriptState.h"
#include "Task.h"
#include <optional>

namespace Moho {
class CDiskWatchHost;

// A user state outlives its task stage. Forms registered in groups can
// refer back to the state while the remaining forms are being installed.
class UserLuaState {
public:
    LuaInitGroups groups;
    explicit UserLuaState(CDiskWatchHost* watch=nullptr) : mWatch(watch) {}
    // A host may install data bindings before the first Get.
    ScriptState& VM();
    lua_State* Get();                                                          // 0xac1100
    bool Initialized() const { return mTasks.has_value(); }
    void Tick();
private:
    CDiskWatchHost* mWatch;
    std::optional<ScriptState> mState;
    std::optional<CTaskStage> mTasks;
};

class UserLuaConsole {
public:
    explicit UserLuaConsole(Console&);                                        // 0x108e560
    // Activate one player's VM on this thread and restore the previous
    // one even if a nested host leaves through an exception.
    class Scope {
    public:
        explicit Scope(UserLuaState&);
        ~Scope();
        Scope(const Scope&)=delete;
        Scope& operator=(const Scope&)=delete;
    private:
        UserLuaState* mPrevious;
    };
    static UserLuaState& Current();
private:
    CConFunc mCommand;
};
} // namespace Moho
