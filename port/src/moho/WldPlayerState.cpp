#include "WldPlayerState.h"
#include "LuaCallObserver.h"
#include "LuaTransfer.h"
#include "LuaUtility.h"
#include "MeshRenderer.h"
#include "ScrDiskWatcher.h"
#include "SessionLaunch.h"
#include "UserArmyVector.h"
#include "UserFrame.h"
#include <cstring>

namespace Moho {
namespace {
struct Top {
    lua_State* L;
    int top=lua_gettop(L);
    ~Top() { lua_settop(L,top); }
};

void CampaignMods(lua_State* user) {
    if (!user) return;
    Top restore{user};
    auto get=LuaImportedField(user,"/lua/system/mods.lua","GetCampaignModsForSession");
    if (!get.Push()) throw LuaRuntimeError("missing GetCampaignModsForSession");
    if (LuaCallback(user,0,1,"GetCampaignModsForSession")) {
        auto* reason=lua_tostring(user,-1);
        throw LuaRuntimeError(reason ? reason:"GetCampaignModsForSession failed");
    }
    lua_setglobal(user,"__active_mods");                                        // 0xa88b5a
}

bool ReadOptions(const LuaObject& scenario,lua_State* user,bool replay) {
    if (scenario.Type()!=LUA_TTABLE) return replay;
    auto* L=scenario.State();
    Top restore{L};
    scenario.Push();
    lua_getfield(L,-1,"type");
    if (auto* type=lua_tostring(L,-1); type && !std::strcmp(type,"campaign"))
        CampaignMods(user);
    if (replay) return true;                                                  // 0xa88c4f
    lua_pop(L,1);
    lua_getfield(L,-1,"Options");
    if (!lua_istable(L,-1)) return false;
    lua_getfield(L,-1,"AllowObservers");
    return lua_toboolean(L,-1)!=0;
}
} // namespace

WldPlayerState::WldPlayerState(const LaunchInfoBase& info,const SessionRestartData& launch,
                               const STIMap& terrain,lua_State* game,lua_State* user,
                               CDiskWatchHost* watch)
    : start(launch),vision(float(terrain.Width()),float(terrain.Height())),
      armyCount(info.mArmies.size()),scenario(LuaDecode(info.mScenarioInfo,game)),
      betsEnabled(info.mUnknown98),allowObservers(ReadOptions(scenario,user,launch.replay)),
      focus(unsigned(info.mUnknown68)),flag530(info.mUnknown88) {
    scene.map=&terrain;
    buildTemplate.ClearTemplate();
    placement.map=&terrain;
    placement.checkPlacement=true;                                           // +0x531
    placement.buildTemplate=&buildTemplate;

    auto watcher=watch ? std::make_unique<ScrDiskWatcherTask>(game,*watch)
                       : std::make_unique<ScrDiskWatcherTask>(game);
    tasks.NewThread(watcher.get(),true);                                      // 0xa88d90
    watcher.release();

    const auto bounds=terrain.Bounds();
    center=(bounds.low+bounds.high)*.5f;
    draw::MeshRenderer::Get().Tree().Resize(terrain.Width(),terrain.Height()); // 0xa88f60
}

void WldPlayerState::Attach(UserFrameReceiver& frames) {
    frames.Player().armies=UserArmySlots(armyCount);
    frames.localArmy=focus;
    frames.vision=&vision;
}
} // namespace Moho
