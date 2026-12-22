#include "UserLuaConsole.h"
#include "GameLightFx.h"
#include "GameLightFxLua.h"
#include "ScrDiskWatcher.h"
#include <memory>
#include <utility>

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

struct UserLuaState::Lights {
    GameLightFx owner;
    GameLightFxBindings bindings;
    Lights(LuaInitGroups& groups,GameLightFxHost host)
        : owner(std::move(host)),bindings(groups,owner) {}
};

UserLuaState::UserLuaState(CDiskWatchHost* watch):UserLuaState(watch,{}) {}
UserLuaState::UserLuaState(CDiskWatchHost* watch,GameLightFxHost lighting)
    : mWatch(watch),mLights(std::make_unique<Lights>(groups,std::move(lighting))) {}
UserLuaState::~UserLuaState() {
    // Stop scripts first, then unlink the forms and release their owner's
    // imported table while the user VM is still alive.
    mTasks.reset();
}
GameLightFx& UserLuaState::Lighting() { return mLights->owner; }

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
