#pragma once
#include "LuaBinder.h"
#include <atomic>
#include <memory>

namespace Moho {
class LoadingScreen;

// The simulation and interface can run on different threads. The only
// shared state between their script calls is the completion bit at 18f40c8.
using LoadingTransition=std::shared_ptr<const std::atomic<bool>>;
void SetLoadingTransition(lua_State*,LoadingTransition);

class LoadingTransitionBinding final : public CScrLuaBinder {
public:
    explicit LoadingTransitionBinding(LuaInitGroups&,LoadingTransition={});
    void Apply(lua_State*) const override;
private:
    LoadingTransition mTransition;
};

// User callbacks borrow the screen while the player's VM can invoke them.
// The Core query can also be installed independently in a simulation VM.
class LoadingScreenLuaBindings {
public:
    LoadingScreenLuaBindings(LuaInitGroups&,LoadingScreen&);
private:
    CScrLuaBinder mShow,mLoadComplete,mRaise,mEnable;
    LoadingTransitionBinding mQuery;
};
} // namespace Moho
