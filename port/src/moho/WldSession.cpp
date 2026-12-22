#include "WldSession.h"
#include "UserFrameServices.h"
#include "GroundDecals.h"
#include "Localization.h"
#include "ReplayFile.h"
#include "SceneLights.h"
#include "ScriptState.h"
#include "UIManager.h"
#include "UIState.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "WldUIProvider.h"
#include "WorldParticles.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
WldSession::WldSession(SessionPhase& phase,SessionLaunchQueue& queue,IWldSessionLoader& loader,
                       SessionExit& exit,DriverFactory create)
    : ui(phase,queue),mPhase(phase),mQueue(queue),mLoader(loader),mExit(exit),
      mCreate(std::move(create)) {
    ui.poll=[this] { mDriver->Poll(); };
    ui.release=[this] { mDriver->Release(); };
    events.Hooks().user=[this] { return mUser; };
    events.Hooks().playing=[this] { return mDriver ? mMenu:nullptr; };
}
WldSession::~WldSession() {
    if (mDriver || mWorld.script) Shutdown();
    if (auto* launch=mQueue.Pending(); launch && launch->mClients)
        launch->mClients->SetEvents(nullptr);
}

void WldSession::BindUI(UIState& menu,lua_State* user,WldUIBindings& bindings) {
    mMenu=&menu;
    mUser=user;
    ui.provider=[&bindings] { return bindings.Current(); };
    resetProvider=[&bindings] { bindings.Reset(); };
}

void WldSession::Preload() {
    Shutdown();
    if (savePreferences) savePreferences();
    if (mMenu) mMenu->StartGameUI(mUser);
    auto& launch=*mQueue.Pending();
    if (auto* provider=ui.Current()) provider->StartLoadingDialog(launch.mName);
    mLoader.Request(launch.mName.c_str(),launch.mInfo->mScenarioMods);
    launch.mClients->SetEvents(&events);
    mPhase.phase=2;
}

bool WldSession::Loading() {
    auto& launch=*mQueue.Pending();
    launch.mClients->Poll();
    if (!mLoader.Ready()) return false;
    auto result=mLoader.Take();
    if (!result.map) {
        mExit.Request();
        return true;
    }
    if (!result.script || !result.map->mTerrain || !result.map->mTerrain->HasMap())
        throw std::logic_error("incomplete world load");

    std::unique_ptr<gpg::Stream> replay;
    if (launch.mFlag24) {
        auto name=LOC(mUser,"<LOC Engine0030>LastGame");
        auto* fresh=launch.mInfo->AsNew();
        if (fresh && record) replay=record(name);
        if (!replay || !WriteReplayHeader(*replay,launch.mName,*fresh)) {
            replay.reset();
            launch.mFlag24=false;
        }
    }
    mWorld=std::move(result);
    auto& info=*launch.mInfo;
    info.mMap=std::make_unique<STIMap>(mWorld.map->mTerrain->Map());
    auto* L=mWorld.script->Get();
    lua_pushliteral(L,"__language");
    lua_rawget(L,LUA_GLOBALSINDEX);
    const char* language=lua_tostring(L,-1);
    info.mUnknown6c=language ? language:"";
    lua_pop(L,1);
    mRestart.Capture(launch);
    mPhase.canRestart=bool(mRestart.info);
    // The original also wrote the rules and prop pointers into the launch
    // record. Keep both native pointers in mWorld and lend them to the driver.
    SimDriverStart start{std::move(launch.mClients),std::move(replay),launch.mInfo,launch.mLocalIndex};
    mDriver=mCreate(std::move(start),mWorld,mRestart);
    if (!mDriver) throw std::runtime_error("missing world session driver");
    if (auto* frame=mDriver->FrameServices()) {
        frame->Prepare(info);
        frame->phase=&mPhase;
        if (mMenu) frame->ui=mMenu;
        if (lights) frame->lights=lights;
    }
    mPhase.phase=3;
    return true;
}

void WldSession::Initialize() {
    if (mMenu) mMenu->StartGameUI(mWorld.script->Get());
    if (beginFrame) beginFrame();
    mDriver->ReceiveFrame();
    if (endFrame) endFrame();
    auto* manager=CUIManager::Current();
    bool skip=skipInterface ? skipInterface():manager && manager->SkipInterface();
    mPhase.phase=skip ? 8:5;
}

void WldSession::Playing(float elapsed) {
    mDriver->Poll();
    mDriver->Advance(elapsed);
    ui.UpdateTimeouts(&mDriver->Clients());
}

void WldSession::Shutdown() {
    if (mDriver) {
        mDriver->Shutdown();
        while (mDriver->FramePending()) mDriver->ReceiveFrame();
    }
    if (!mPhase.Loading() && !mPhase.Stopping()) mExit.Request(7,true);
    if (detach) detach();
    if (auto* provider=ui.Current()) provider->DestroyGameInterface();
    if (ui.Current() && resetProvider) resetProvider();
    CWorldParticles::Get().Clear();
    if (lights) lights->Clear();
    if (decals) decals->Clear();
    if (mMenu) mMenu->ReleaseGameUI();
    if (mDriver) mDriver->DestroyPlayer();
    mRestart={};
    mWorld={};
    mPhase.canRestart=false;
    mPhase.phase=0;
    mDriver.reset();
}

void WldSession::ReturnToMenu() {
    Shutdown();
    if (mMenu) mMenu->StartFrontEndUI();
}

bool WldSession::Update(float elapsed) {
    mLoader.Update();
    for (;;) {
        switch (mPhase.phase) {
        case 0: mLoader.Activate(); return true;
        case 1: Preload(); return true;
        case 2:
            if (!Loading()) return true;
            break;
        case 3:
            mDriver->Poll();
            if (!mDriver->FramePending()) return true;
            mPhase.phase=4;
            break;
        case 4: Initialize(); break;
        case 5: case 6: case 7: case 9: case 10:
            if (!ui.Advance(mDriver->Clients())) return true;
            break;
        case 11:
            if (!ui.ExitRequested()) Playing(elapsed);
            return true;
        case 12: mRestart.Begin(mQueue); return true;
        case 13: ReturnToMenu(); return true;
        default: return true;
        }
    }
}
} // namespace Moho
