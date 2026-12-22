#pragma once
#include "SimBoot.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "UserFramePump.h"
#include "WldSession.h"
#include "WldPlayerState.h"

namespace Moho {
class CameraList;

// Objects with player-side references are destroyed before the world map,
// rules and script. The command sink belongs to the simulation driver.
class WldSessionPlayer {
public:
    WldSessionPlayer(SimDriverRuntime&,WldSessionLoad&,std::unique_ptr<WldPlayerState>,lua_State* user);
    SimDriverRuntime& runtime;
    WldSessionLoad& world;
    std::unique_ptr<WldPlayerState> state;
    const SessionRestartData& start;
    UserCommandDB commands;
    SimConsoleContext view;
    UserOrderContext orders;
    UserFrameReceiver frames;
    CTaskStage& tasks;
    UserFramePump pump;
    unsigned hoveredId=~0u;
    CommandGhostResources* ghosts=nullptr;
    UserFrameServices services;
private:
    UserOrderContext& Configure();
};

struct WldDriverFactory {
    SimWorkerHost& workers;
    lua_State* user=nullptr;
    SimInit init{};
    SimSessionOptions simulation{};
    CameraList* cameras=nullptr;
    std::function<void(WldSessionPlayer&)> attach,detach;
    std::unique_ptr<IWldSessionDriver> operator()(SimDriverStart,WldSessionLoad&,
                                                  const SessionRestartData&) const;
};

class WldSessionDriver final : public IWldSessionDriver {
public:
    WldSessionDriver(std::unique_ptr<SimDriverRuntime>,const WldDriverFactory&,
                     WldSessionLoad&,std::unique_ptr<WldPlayerState>);
    IClientManager& Clients() override;
    void Poll() override;
    void Release() override;
    bool FramePending() override;
    void ReceiveFrame() override;
    void Advance(float elapsed) override;                                      // 0xa81f37
    void Shutdown() override;
    void DestroyPlayer() override;
    UserFrameServices* FrameServices() override { return mPlayer ? &mPlayer->services:nullptr; }
    WldSessionPlayer* Player() const { return mPlayer.get(); }
private:
    std::unique_ptr<SimDriverRuntime> mRuntime;
    std::unique_ptr<WldSessionPlayer> mPlayer;
    CameraList& mCameras;
    std::function<void(WldSessionPlayer&)> mDetach;
};
} // namespace Moho
