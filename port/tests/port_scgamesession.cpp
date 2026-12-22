#include "gsm_launch_fixture.h"
#include "SCGameSessionManager.h"
#include "UserPrefs.h"
#include "scgamesession_fixture.h"
extern "C" {
#include <lauxlib.h>
}

namespace gsmsession {
struct Native {
    ScriptState vm;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps/test","/maps/longname","/maps/incomplete","/maps/tiny","/maps/other","/maps/eight"})
            DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
        Check(!vm.Run(scInit,"@fixture"));
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(SCTrial t) {
        CUserPrefs prefs;
        auto* L=prefs.State();
        Check(!luaL_dostring(L,("return "+t.Profile()).c_str()));
        prefs.WriteObject("profile",LuaObject(L,-1));
        lua_pop(L,1);
        Check(!vm.Run(t.InitVM(),"@settings"));
        GSMGameData g;
        g.mUnknown14=t.Flags();
        g.mUnknown48="unused";
        g.mUnknown64=t.Path();
        g.mUnknown80=t.Limit();
        g.mVictory=t.Victory();
        g.mUnitCap=t.Cap();
        g.mUnknown11C=t.Prebuilt();
        g.mUnknown138=t.Rush();
        g.mUnknown100=t.Fog();
        g.mSpawn=t.Spawn();
        g.mUnknown154=t.Allow();
        g.mUnknown158=t.Difficulty();
        g.mUnknown15C=t.NoNIS();
        g.mUnknown1A5=t.Ranked();
        g.mUnknown1B7=t.DLC();
        for (auto& item:t.Options()) g.mOptions.insert(item);
        g.mUnknownBC=t.Seed();
        g.mUnknownD0=t.Opt();
        g.mUnknownD1=t.Replays();
        g.mUnknownD4=t.Owner();
        g.mUnknownD8=t.Speed();
        g.mUnknownDC=t.Adjustable();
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
            p.mUnknown5C=t.Group(j);
            p.mUnknown24=t.Team(j);
            p.mUnknown1C=t.ArmyColor(j);
            p.mUnknown20=t.Color(j);
            p.mDifficulty=t.AI(j);
            p.mUnknown35=t.Start(j);
            p.mUnknown36=t.Ready(j);
            p.mUnknown2C=t.Civilian(j);
            for (auto& kv:t.Fields(j)) p.mUnknown94.insert(kv);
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
        SCGameSessionHost host;
        host.preferences=t.i%14?&prefs:nullptr;
        host.lua=vm.Get();
        host.ticks=[] { return 1; };
        host.noNIS=t.ForceNoNIS();
        host.mute=Muted;
        auto s=SCGameSessionManager::Create(host);
        GSMPlayerData owner;
        owner.mUnknown10=t.Local();
        s->Host(g,owner);
        s->UpdateGame(g);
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
        if (!(t.i&1)) s->BindLaunch(*transport);
        s->SetTransport(transport);
        GameSessionManager& base=*s;
        bool ok=t.ViaLaunch()?base.Launch(true):base.StartMatch(vm.Get(),queue);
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
        lua_getglobal(vm.Get(),"calls");
        Settings(out->mUnknown15C,prefs.ReadInt("profile.LoadingFaction",-1),int(lua_tointeger(vm.Get(),-1)));
        lua_pop(vm.Get(),1);
        for (auto& entry:out->mPlayers) {
            auto& p=entry.second;
            std::printf(" slot%u",p.mUnknown35);
            Player(entry.first,p.mUnknown10,p.mUnknown14,p.mUnknown18,p.mUnknown24,p.mUnknown29,
                   p.mUnknown2A,p.mUnknown2B,p.mUnknown30,p.mUnknown40,p.mUnknown5C);
        }
        if (launch) {
            std::printf(" ranked%u",launch->mInfo->mUnknown98);
            ReadLaunch(launch,s.get());
        }
        queue.Take().reset();
        if (t.i==0) {
            auto other=GameSessionManager::Create();
            Check(!transport->startMatch(*other));
            auto expired=std::weak_ptr<GameSessionManager>(s);
            s.reset();
            Check(expired.expired() && !transport->startMatch(*other));
        }
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace gsmsession

int main(int argc,char** argv) { return gsmsession::Run<gsmsession::Native>(argc,argv); }
