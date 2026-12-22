#include "WldSessionDriver.h"
#include "CameraList.h"
#include "GameRulesImpl.h"
#include "ScriptState.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "WorldParticles.h"
#include <stdexcept>

namespace Moho {
UserOrderContext& WldSessionPlayer::Configure() {
    view.session=&runtime.Commands();
    view.lua=world.script->Get();
    view.army=unsigned(runtime.Commands().mFocusArmy);
    orders.rules=world.rules.get();
    orders.playable=&world.map->mTerrain->Map().PlayableArea();
    return orders;
}

WldSessionPlayer::WldSessionPlayer(SimDriverRuntime& driver,WldSessionLoad& data,
                                   const SessionRestartData& launch,lua_State* user)
    : runtime(driver),world(data),start(launch),commands(launch.localIndex),
      orders(driver.Commands(),commands,view),
      frames(Configure(),data.map->mTerrain->Map().Width(),data.map->mTerrain->Map().Height()),
      pump(orders,frames,tasks,user) {
    frames.Player().clients=&driver.Commands().Clients();
    services.sources=&start.sources;
    services.terrain=data.map->mTerrain.get();
    services.particles=&CWorldParticles::Get();
    frames.services=&services;
}

std::unique_ptr<IWldSessionDriver> WldDriverFactory::operator()(SimDriverStart start,
        WldSessionLoad& world,const SessionRestartData& launch) const {
    if (!world.rules || !world.map || !world.map->mTerrain || !world.map->mTerrain->HasMap() ||
        !world.script || !start.launch)
        throw std::invalid_argument("incomplete simulation launch");
    SimInit boot=init;
    boot.mapName=launch.name.c_str();
    SimSessionOptions options=simulation;
    if (start.launch->AsNew() && world.map->mProps) options.props=&world.map->mProps->mProps;
    auto runtime=SimDriverRuntime::Create(workers,std::move(start),*world.rules,boot,options);
    return std::make_unique<WldSessionDriver>(std::move(runtime),*this,world,launch);
}

WldSessionDriver::WldSessionDriver(std::unique_ptr<SimDriverRuntime> runtime,
        const WldDriverFactory& host,WldSessionLoad& world,const SessionRestartData& launch)
    : mRuntime(std::move(runtime)),
      mPlayer(std::make_unique<WldSessionPlayer>(*mRuntime,world,launch,host.user)),
      mCameras(host.cameras ? *host.cameras:CameraList::Get()),mDetach(host.detach) {
    mPlayer->services.cameras=&mCameras;
    mPlayer->services.exitOnGameOver=host.workers.Option("/exitongameover");
    mPlayer->services.restartOnGameOver=host.workers.Option("/restartongameover");
    if (host.attach) host.attach(*mPlayer);
}
IClientManager& WldSessionDriver::Clients() { return mRuntime->Commands().Clients(); }
void WldSessionDriver::Poll() { mRuntime->Poll(); }
void WldSessionDriver::Release() { mRuntime->Control().Release(); }
bool WldSessionDriver::FramePending() { return mRuntime->Control().FramePending(); }
void WldSessionDriver::ReceiveFrame() {
    if (auto frame=mRuntime->TakeFrame()) mPlayer->frames.Apply(*frame);
}
void WldSessionDriver::Advance(float elapsed) {
    mRuntime->Commands().SetCameras(mCameras.Views());
    UserFramePump::Source source{[this] { return FramePending(); },
                                [this] { return mRuntime->TakeFrame(); }};
    mPlayer->pump.Advance(elapsed,source,mPlayer->hoveredId,mPlayer->ghosts);
    mRuntime->Commands().Slot10();
}
void WldSessionDriver::Shutdown() { mRuntime->Shutdown(); }
void WldSessionDriver::DestroyPlayer() {
    if (mPlayer && mDetach) mDetach(*mPlayer);
    mPlayer.reset();
}
} // namespace Moho
