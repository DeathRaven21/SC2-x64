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
struct Native {
    ScriptState vm;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps/test","/maps/longname","/maps/incomplete","/maps/tiny","/maps/other","/maps/eight"})
            DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
        Check(!vm.Run(init,"@fixture"));
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(Trial t) {
        GSMGameData g;
        g.mUnknown14=t.Flags();
        g.mUnknown48=t.Map();
        g.mUnknown64="/maps/unrelated";
        g.mUnknownBC=t.Seed();
        g.mUnknownD0=t.Opt();
        g.mUnknownD1=t.Ranked();
        g.mUnknownD4=t.Owner();
        g.mUnknownD8=-22;
        g.mUnknownDC=true;
        g.mUnknownDD=t.Campaign();
        for (U j=0;j<t.Count();++j) {
            auto& p=g.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(j);
            p.mUnknown18=9;
            p.mUnknown28=Byte(j);
            p.mUnknown29=t.Faction(j);
            p.mUnknown2A=j<t.Humans();
            p.mUnknown2B=t.Observer(j);
            p.mUnknown40=t.Name(j);
        }
        Peer peers[9];
        auto ids=t.Peers();
        auto link=std::make_shared<GSMConnection>();
        for (U i=0;i<ids.size();++i) {
            auto& p=peers[i];
            p.id=ids[i];
            link->SetPeer(p.id,&p);
            p.Register(110,120,link->Adapter());
            p.Register(130,200,link->Adapter());
        }
        auto s=GameSessionManager::Create(g,t.Local());
        SessionPhase phase{};
        SessionLaunchQueue queue(phase);
        s->AddListener(9,[&](const auto& event){
            Check(event.kind==9 && queue.Pending());
            std::printf(" event%d",s->SessionState());
            return true;
        });
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->userLua=vm.Get();
        transport->queue=&queue;
        transport->connection=link;
        s->SetTransport(transport);
        bool ok=t.ViaLaunch()?s->Launch(true):s->StartMatch(vm.Get(),queue);
        auto* launch=queue.Pending();
        Check(t.ViaLaunch()?ok:(ok==bool(launch)));
        Check(link->PeerSnapshot().empty());
        for (U i=0;i<ids.size();++i) {
            auto& p=peers[i];
            std::printf(" w%u.%u.%u",ids[i],p.Receiver(110)==&link->Adapter(),p.Receiver(130)==&link->Adapter());
        }
        std::printf(" =%u.%d.%u",unsigned(ok),s->SessionState(),U(phase.phase));
        auto out=s->CopyGame();
        std::printf(" speed%d.%u",out->mUnknownD8,out->mUnknownDC);
        for (auto& entry:out->mPlayers) {
            auto& p=entry.second;
            Player(entry.first,p.mUnknown10,p.mUnknown14,p.mUnknown18,p.mUnknown24,p.mUnknown29,
                   p.mUnknown2A,p.mUnknown2B,p.mUnknown30,p.mUnknown40,p.mUnknown5C);
        }
        if (launch) {
            Check(launch->mManager.get()==s.get());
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
        queue.Take().reset();
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace gsmsession

int main(int argc,char** argv) { return gsmsession::Run<gsmsession::Native>(argc,argv); }
