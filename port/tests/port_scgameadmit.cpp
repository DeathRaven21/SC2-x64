#include "SCGameSessionManager.h"
#include "DiskBootstrap.h"
#include "scgameadmit_fixture.h"

namespace scgameadmit {
using namespace Moho;
void Show(const GSMPlayerData& p) {
    Display(p.mUnknown10,p.mUnknown24,p.mUnknown1C,p.mUnknown20,p.mUnknown35,p.mUnknown2A,p.mUnknown2B);
}
void Roster(const GSMGameData& game) {
    for (const auto& item:game.mPlayers) {
        std::printf(" #%u",item.first);
        Show(item.second);
    }
}

struct Native {
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(gsmhost::Input input) {
        Trial t{input.i};
        GSMGameData game;
        game.mUnknown24=t.Limit();
        game.mUnknown25=t.Humans();
        game.mUnknown64="/maps/lobby.lua";
        game.mUnknown80=t.Starts();
        game.mUnknown154=t.Allow();
        game.mUnknown1B4=t.Finalized();
        game.mUnknown1A0=3;
        for (U j=0;j<t.Count();++j) {
            auto& p=game.mPlayers.emplace(t.Slot(j),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(j);
            p.mUnknown24=t.Team(j);
            p.mUnknown1C=t.ArmyColor(j);
            p.mUnknown20=19;
            p.mUnknown28=t.Slot(j);
            p.mUnknown35=t.Start(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2B=t.Observer(j);
        }
        SCGameSessionHost host;
        host.ticks=[] { return 1; };
        auto owner=SCGameSessionManager::Create(host);
        GameSessionManager& s=*owner;
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->publish=[](const auto& changed) { std::printf(" pub");Roster(changed); };
        s.SetTransport(transport);
        GSMPlayerData local;
        local.mUnknown10=t.Local();
        local.mUnknown2A=true;
        local.mUnknown28=4;
        if (!t.Mode()) Check(owner->PrepareLocalHost(game,local));
        else if (t.Mode()==1) Check(s.PrepareJoin(game,local));
        else s.Host(game,local);
        auto dump=[&] {
            auto data=s.CopyGame();
            Mode(s.Active(),s.SessionState(),data->mUnknown25,data->mUnknown80);
            Roster(*data);
        };
        dump();
        Check(s.UpdateGame(game));
        if (t.Gate()) s.AddListener(12,[](const auto& e) {
            const auto& p=e.admission->candidate;
            return Inspect(p.mUnknown10,p.mUnknown24,p.mUnknown1C,e.admission->reason);
        });
        if (t.Launching()) owner->BeginCountdown();
        Team(s.DefaultAITeam());
        GSMPlayerData candidate;
        candidate.mUnknown10=t.Candidate();
        candidate.mUnknown24=77;
        candidate.mUnknown1C=t.ArmyColor(0);
        candidate.mUnknown20=15;
        candidate.mUnknown28=99;
        candidate.mUnknown35=91;
        U reason=3;
        bool ok=s.AdmitPlayer(candidate,reason);
        Result(ok,reason);
        Show(candidate);
        Team(s.DefaultAITeam());
        GSMPlayerData target;
        target.mUnknown10=t.Target();
        for (int n=0;n<2;++n) {
            reason=5;
            ok=t.ByRequest()?s.RequestObserve(reason):s.Observe(target,reason);
            Result(ok,reason);
        }
        dump();
    }
};
} // namespace scgameadmit

int main(int argc,char** argv) { return gsmhost::Run<scgameadmit::Native>(argc,argv); }
