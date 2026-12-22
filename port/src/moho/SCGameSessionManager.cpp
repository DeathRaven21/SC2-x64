#include "SCGameSessionManager.h"
#include "GSMOptions.h"
#include "Localization.h"
#include "UIDialog.h"
#include "gpg/Time.h"
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho {
SCGameSessionManager::SCGameSessionManager(SCGameSessionHost host)
    : mLastTicks(host.ticks?host.ticks():gpg::time::GetTicks()),mHost(std::move(host)) {}

std::shared_ptr<SCGameSessionManager> SCGameSessionManager::Create(SCGameSessionHost host) {
    return std::make_shared<SCGameSessionManager>(std::move(host));
}

LuaObject SCGameSessionManager::DefaultOptions(lua_State* L) {
    lua_newtable(L);
    auto number=[&](const char* key,lua_Number value) {
        lua_pushnumber(L,value);
        lua_setfield(L,-2,key);
    };
    number("InitialEnergy",4000);
    number("InitialMass",1600);
    number("InitialResearch",5);
    lua_pushliteral(L,"none");
    lua_setfield(L,-2,"TeamLock");
    number("NoRushRadius",100);
    LuaObject result(L,-1);
    lua_pop(L,1);
    return result;
}

LuaObject SCGameSessionManager::EmptyOptions(lua_State* L) {
    return gsm::EmptyOptions(L);
}

void SCGameSessionManager::LaunchDialog() const {
    if (!mHost.dialog) return;
    constexpr auto launching="<LOC order_0014>Launching";
    auto text=LOC(mHost.lua,launching);
    DialogRequest request;
    request.text=text.c_str();
    request.waiting=true;
    request.pause=true;
    mHost.dialog(request);
}

void SCGameSessionManager::BeginCountdown() {
    const bool skip=mGame.mUnknown1A0==3;
    mCountdown=skip?2.f:3.45f;
    mLaunching=true;
    if (!skip) LaunchDialog();
}

void SCGameSessionManager::ShowLaunching() {
    mLaunching=true;
    if (mHost.dialogVisible && mHost.dialogVisible()) return;
    if (mGame.mUnknown1A0!=3) LaunchDialog();
}

void SCGameSessionManager::CancelCountdown() {
    mCountdown=0;
    if (mLaunching) {
        mLaunching=false;
        if (mHost.toggleDialog) mHost.toggleDialog(false);
    }
}
} // namespace Moho
