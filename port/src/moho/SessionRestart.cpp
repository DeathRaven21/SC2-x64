#include "SessionLaunch.h"
#include "LaunchCommandVector.h"

namespace Moho {

void SessionLaunch::SetupLocal(const char* playerName) {
    auto& sources=mInfo->mCommandSources;
    InsertLaunchCommandSources(sources,sources.size(),1,{0,playerName,~0u});
    mLocalIndex=0;
    BVIntSet local;
    local.Add(mLocalIndex);
    for (auto& army:mInfo->mArmies) army.mCommandSources=local;
    mClients=CreateClientManager(1,0,true);
    mClients->AddLocal(playerName,0,0,mLocalIndex);
}

void SessionRestartData::Capture(const SessionLaunch& launch) {
    name=launch.mName;
    sources=launch.mInfo->mCommandSources;
    localIndex=launch.mLocalIndex;
    createReplay=launch.mFlag24;
    replay=launch.mReplay;
    restrictSpeed=launch.mFlag26;
    manager=launch.mManager;
    if (!launch.mReplay && !launch.mFlag26) info=launch.mInfo->Restart();
    else info.reset();
}

bool SessionRestartData::Begin(SessionLaunchQueue& queue) const {
    if (!info || localIndex>=sources.size()) return false;
    auto launch=std::make_unique<SessionLaunch>();
    launch->mManager=manager;
    launch->mName=name;
    launch->mInfo=info;
    launch->mFlag24=createReplay;
    launch->SetupLocal(sources[localIndex].mName.c_str());
    queue.Begin(std::move(launch));
    return true;
}

} // namespace Moho
