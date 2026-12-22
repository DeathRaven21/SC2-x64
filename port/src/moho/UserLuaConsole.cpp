#include "UserLuaConsole.h"
#include "ScrDiskWatcher.h"
#include <memory>

namespace Moho {
namespace {
thread_local UserLuaState* active=nullptr;

void LuaCommand(const ConsoleArgs& args) {                                     // 0xac1270
    if (args.size()<2) return;
    std::string chunk=args[1].c_str();
    for (std::size_t i=2;i<args.size();++i) {
        chunk+=' ';
        chunk+=args[i].c_str();
    }
    ConsolePrint("%s",chunk.c_str());
    TryLuaChunk(UserLuaConsole::Current().Get(),chunk.c_str());
}
}

ScriptState& UserLuaState::VM() {
    if (!mState) mState.emplace();
    return *mState;
}

lua_State* UserLuaState::Get() {
    auto* L=VM().Get();
    if (mTasks) return L;
    auto& stage=mTasks.emplace();
    try {
        auto watcher=mWatch?std::make_unique<ScrDiskWatcherTask>(L,*mWatch)
                           :std::make_unique<ScrDiskWatcherTask>(L);
        stage.NewThread(watcher.get(),true);
        watcher.release();
        groups.core.Apply(L);
        groups.user.Apply(L);
    } catch (...) {
        mTasks.reset();
        throw;
    }
    return L;
}

void UserLuaState::Tick() {
    if (mTasks) mTasks->Tick();
}

UserLuaConsole::Scope::Scope(UserLuaState& state) : mPrevious(active) { active=&state; }
UserLuaConsole::Scope::~Scope() { active=mPrevious; }

UserLuaState& UserLuaConsole::Current() {
    if (active) return *active;
    static UserLuaState fallback;
    return fallback;
}

UserLuaConsole::UserLuaConsole(Console& registry)
    : mCommand(registry,"LUA","Run a bit of lua code.",LuaCommand) {}
} // namespace Moho
