#include "GameSessionManager.h"
#include "gsmsubmit_fixture.h"

namespace gsmsubmit {
static Player Read(const GSMPlayerData& p) { return {p.mUnknown10,p.mUnknown24,p.mUnknown28,p.mUnknown2A}; }
static GSMPlayerData Make(Player p) {
    GSMPlayerData out;
    out.mUnknown10=p.id;
    out.mUnknown24=p.team;
    out.mUnknown28=p.slot;
    out.mUnknown2A=p.human;
    return out;
}
static GSMGameData Make(Trial t,bool incoming) {
    GSMGameData g;
    g.mUnknown14=t.Option(incoming);
    for (U j=0;j<t.Size(incoming);++j) {
        auto p=t.Entry(incoming,j);
        g.mPlayers.emplace(p.slot,Make(p));
    }
    return g;
}
static void Display(const GSMGameData& game) {
    std::printf(" [%u",game.mUnknown14);
    for (const auto& entry:game.mPlayers) {
        std::printf(" #%u",entry.first);
        Read(entry.second).Display();
    }
    std::printf("]");
}
struct Native {
    std::shared_ptr<GameSessionManager> manager;
    explicit Native(Trial t) {
        auto g=Make(t,false);
        manager=GameSessionManager::Create(g,t.Local());
        if (t.Guest()) Check(manager->PrepareJoin(g,Make(t.Entry(false,0))));
        auto actions=std::make_shared<GameSessionManager::Transport>();
        actions->publish=[](const GSMGameData& game) { std::printf(" publish"); Display(game); };
        actions->submitGame=[](const GSMGameData& g,U who) { std::printf(" sendG%u",who); Display(g); };
        actions->submitPlayer=[](const GSMPlayerData& p,U who) {
            std::printf(" sendP%u",who);
            Read(p).Display();
        };
        manager->SetTransport(actions);
        manager->AddListener(7,[](auto&) { std::printf(" changed");return true; });
    }
    bool Submit(Trial t) {
        switch (t.i%4) {
            case 0: return manager->SubmitGame(Make(t,true),t.Source());
            case 1: return manager->SubmitPlayer(Make(t.Proposed()),t.Source());
            case 2: return manager->SetGameOptions(Make(t,true));
            default: return manager->SetPlayerOptions(Make(t.Proposed()));
        }
    }
    void Show() { Display(*manager->CopyGame()); }
};
} // namespace gsmsubmit
int main(int argc,char** argv) { return gsmsubmit::Run<gsmsubmit::Native>(argc,argv); }
