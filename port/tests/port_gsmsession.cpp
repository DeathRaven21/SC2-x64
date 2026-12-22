#include "gsm_launch_fixture.h"

namespace gsmsession {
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
        if (launch) ReadLaunch(launch,s.get());
        queue.Take().reset();
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace gsmsession

int main(int argc,char** argv) { return gsmsession::Run<gsmsession::Native>(argc,argv); }
