#pragma once
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "SessionLaunch.h"
#include "DiskBootstrap.h"
#include "ScriptState.h"
#include "gsmsession_fixture.h"
extern "C" {
#include <lua.h>
}

namespace gsmsession {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { std::printf(" send%u.%u",id,unsigned(message.Size())); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { std::printf(" disconnect%u",id); }
    std::uint64_t SteamId() const override { return 0; }
};
inline void ReadLaunch(const SessionLaunch* launch,GameSessionManager* s) {
    Check(launch->mManager.get()==s);
    auto& info=*launch->mInfo->AsNew();
    Launch(launch->mFlag24,launch->mReplay,launch->mFlag26,launch->mLocalIndex,
           launch->mName,info.mUnknown68,info.mUnknown88,info.mRandomSeed);
    for (auto& src:info.mCommandSources)
        std::printf(" s%u.%u[%s]",src.mIndex,src.mId,src.mName.c_str());
    for (auto& a:info.mArmies) {
        std::printf(" a%u",a.mCommandSources.Count());
        for (U pos=a.mCommandSources.GetNext(~0u),left=a.mCommandSources.Count();left;
             --left,pos=a.mCommandSources.GetNext(pos))
            std::printf(".%u",pos);
    }
    auto& m=*launch->mClients;
    std::printf(" n%u",m.ClientCount());
    for (U i=0;i<m.ClientCount();++i) {
        auto* p=m.Client(i);
        if (p) std::printf(" c%u.%u.%u[%s]",p->mIndex,p->mId,p->ValidCommandSources().GetNext(~0u),p->mNickname.c_str());
        else std::printf(" -");
    }
    for (int i=-1;i<=int(info.mArmies.size());++i) {
        std::printf(" r");
        for (int j=0;j<5;++j) std::printf(".%u",s->NextArmyPlayer(i));
    }
    Bytes(info.mScenarioInfo);
    Bytes(info.mScenarioMods);
    for (auto& team:info.mTeamInfo) Bytes(team);
}
} // namespace gsmsession
