#include "UserFrameServices.h"
#include "CameraEvents.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "ConsoleOutput.h"
#include "GroundDecals.h"
#include "SessionLaunch.h"
#include "LuaCallObserver.h"
#include "LuaTransfer.h"
#include "SceneLights.h"
#include "SessionPhase.h"
#include "SessionSave.h"
#include "SimFrame.h"
#include "UIManager.h"
#include "UISceneDisplay.h"
#include "UIState.h"
#include "UserOrder.h"
#include "WldTerrainRes.h"
#include "WorldParticles.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void UserFrameServices::Prepare(LaunchInfoBase& launch) {
    betsEnabled=launch.mUnknown98;                                              // 0xa8868b
    if (auto* load=launch.AsLoad()) {
        auto saved=std::static_pointer_cast<SSessionSaveData>(load->mUnknownA0);
        if (saved) selections={saved,&saved->mSelectionSets};                   // 0xa88f7a
    }
}

CameraImpl* UserFrameServices::Begin(const SimFrame& f,bool firstStop) {
    auto* camera=cameras ? cameras->Find("WorldCamera"):nullptr;                // 0xa89f79
    if (firstStop && endManager) endManager();                                  // 0xa89fc9
    request.state=f.mRequestState;
    betsEnabled=f.mBetsEnabled;
    // Only the request and response states replace the last participants.
    if (request.state==4 || request.state==6 || request.state==7) {
        request.source=f.mRequestSource;
        request.rounds=f.mRounds;
        request.target=f.mRequestTarget;
        auto& notify=request.state==4 ? requestStart:requestEnd;
        if (notify) notify(request);                                            // 0xa8a068
    }
    return camera;
}

void UserFrameServices::Visuals(const SimFrame& f) const {
    if (particles) {
        if (f.mTickComplete) particles->SkipFrame();                           // 0xa8a1fa
        if (f.mWorldParticles) particles->AddAll(*f.mWorldParticles);             // 0xa8a221
    }
    if (decals) decals->Apply(f);                                              // 0xa8a230..0xa8a253
    if (cameras && !f.mCameraShakes.empty()) {
        const auto views=cameras->Cameras();
        for (const auto& shake:f.mCameraShakes)
            for (auto* view:views) if (view) view->shake.Start(shake);          // 0xa8a2ca
    }
    if (terrain)
        for (auto rect:f.mRects) terrain->QueueHeightChange(rect);              // 0xa8a350
}

void UserFrameServices::Sync(const SimFrame& f,UserOrderContext& orders,CameraImpl* camera) const {
    // Shake events reach every camera. Projectile tracking belongs to the
    // world camera and resolves IDs against this frame's updated entities.
    if (camera)
        for (const auto& follow:f.mProjectileCameras)
            FollowProjectile(*camera,orders.entities,follow);                  // 0xa8ae47
    auto* L=orders.view.lua;
    if (!L || f.mSync.empty()) return;
    lua_pushliteral(L,"Sync");
    lua_rawget(L,LUA_GLOBALSINDEX);
    lua_setglobal(L,"PreviousSync");
    {
        auto sync=LuaDecode(f.mSync,L);                                        // 0xa8af3a
        if (!sync.Push()) lua_pushnil(L);
        lua_setglobal(L,"Sync");
    }
    // On failure the player continues with the error object on its stack.
    lua_getglobal(L,"OnSync");
    LuaCallback(L,0,0,"OnSync");                                               // 0xa8b06a
}

void UserFrameServices::UpdateWorld(const SimFrame& f,const UserMeshSight& sight,
                                    UserOrderContext& orders,bool firstStop) {
    if (terrain && f.mHeights)
        terrain->ApplyHeightChanges(*f.mHeights,sight,cameras ? *cameras:CameraList::Get());
    resources=f.mResources;                                                    // 0xa8b187
    for (const auto& text:f.mMessages) {
        if (message) message(text.c_str());
        else ConsolePrint("%s",text.c_str());                                  // 0xa8b23e
    }
    if (!f.mDiscrepancies.empty() && desync) {
        std::vector<std::string> names;
        names.reserve(f.mDiscrepancies.size());
        for (const auto& entry:f.mDiscrepancies)
            names.emplace_back(start && entry.sender<start->sources.size() ?
                               start->sources[entry.sender].mName:std::string{});
        desync(f.mTick,names);                                                 // 0xa8b371
    }
    if (firstStop) {
        if (gameOver) gameOver();
        else if (ui) ui->NoteGameOver();                                       // 0xa8b3bc
        orders.driver.StopRecording();                                         // 0xa8b3d1
        if (exitOnGameOver && exitApplication) exitApplication();
        if (restartOnGameOver && phase) phase->RequestRestart();
    }
    if (selections) RestoreSelectionSets(orders,selections);                    // 0xa8b447
}

void UserFrameServices::NotifyBeat() const {
    if (controllerBeat) controllerBeat();
    else if (ui) {
        if (auto* controller=CUIManager::Current()) controller->OnBeat(*ui);
    }
    ui::SceneDisplay::Get().NotifyUpdate();                                    // 0xa8b6a6
}

void UserFrameServices::Scores(const SimFrame& f,const ArmyScoreTable& current) const {
    if (f.mEliminatedStats && eliminated) eliminated(current);                  // 0xa8b734
    if (f.mVictoryStats && victory) victory(current);                           // 0xa8b773
}
} // namespace Moho
