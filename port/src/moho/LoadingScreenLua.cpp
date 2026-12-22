#include "LoadingScreenLua.h"
#include "LoadingScreen.h"
#include "UIScriptFlag.h"

namespace Moho {
namespace {
char transitionKey;

int Transition(lua_State* L) {                                                  // 0xbebac0, 0xbebb70
    auto signal=ui::ReadFlag<const std::atomic<bool>>(L,&transitionKey);
    lua_pushboolean(L,signal && signal->load());
    return 1;
}

LoadingScreen& Screen(lua_State* L) {
    return *static_cast<LoadingScreen*>(LuaBindingContext(L));
}

int Show(lua_State* L) {                                                        // 0xbeb710, 0xbeb780
    const char* movie=LuaArgument(L,1).ToString();
    Screen(L).Show(movie?movie:"");
    return 0;
}
int LoadComplete(lua_State* L) {                                                // 0xbeb850, 0xbeb8f0
    Screen(L).LoadComplete();
    return 0;
}
int Raise(lua_State* L) {                                                       // 0xbeb930, 0xbeb9b0
    Screen(L).Raise();
    return 0;
}
int Enable(lua_State* L) {                                                      // 0xbeb9d0, 0xbeba80
    Screen(L).SetEnabled(LuaArgument(L,1).ToBoolean());
    // The callback reports a result without pushing another value.
    return 1;
}
const LuaBinding show={"UIShowLoadingScreen","UIShowLoadingScreen - Shows a loading screen with a specified movie.",Show};
const LuaBinding complete={"UILoadingScreenLoadComplete","UILoadingScreenLoadComplete - Lets the loading screen know the game is done loading.",LoadComplete};
const LuaBinding raise={"UILoadingScreenPushToFront",complete.help,Raise};
const LuaBinding enable={"UILoadingAllowPlayerReady","UILoadingAllowPlayerReady - Allows the player to enter the game after load.",Enable};
const LuaBinding transition={"UIGetTransitionToGame","UIGetTransitionToGame - Returns whether or not the the campaign should transition into the game.",Transition};
} // namespace

void SetLoadingTransition(lua_State* L,LoadingTransition signal) {
    ui::BindFlag(L,&transitionKey,std::move(signal));
}

LoadingTransitionBinding::LoadingTransitionBinding(LuaInitGroups& groups,LoadingTransition signal)
    : CScrLuaBinder(groups.core,transition),mTransition(std::move(signal)) {}

void LoadingTransitionBinding::Apply(lua_State* L) const {
    CScrLuaBinder::Apply(L);
    if (mTransition) SetLoadingTransition(L,mTransition);
}

LoadingScreenLuaBindings::LoadingScreenLuaBindings(LuaInitGroups& groups,LoadingScreen& screen)
    : mShow(groups.user,show,"<global>",nullptr,&screen),
      mLoadComplete(groups.user,complete,"<global>",nullptr,&screen),
      mRaise(groups.user,raise,"<global>",nullptr,&screen),
      mEnable(groups.user,enable,"<global>",nullptr,&screen),
      mQuery(groups,screen.Transition()) {}
} // namespace Moho
