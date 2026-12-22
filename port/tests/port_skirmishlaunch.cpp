#include "skirmishlaunch_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/UIDialog.h"

namespace skirmishlaunch {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        GSMGameData game;
        game.mUnknown14=99;
        game.mUnknown80=static_cast<unsigned char>(trial.Capacity());
        game.mUnknown1B7=trial.DLC();
        game.mVictory=trial.Victory();
        game.mSpawn=trial.Spawn();
        for (U j=0;j<trial.Count();++j) {
            GSMPlayerData p;
            p.mUnknown10=trial.Index(j);
            p.mUnknown1C=trial.Color(j);
            p.mUnknown24=trial.Team(j);
            p.mUnknown28=static_cast<unsigned char>(j);
            p.mUnknown2A=trial.Human(j);
            p.mUnknown2B=trial.Observer(j);
            p.mUnknown2D=trial.Ready(j);
            p.mUnknown35=static_cast<unsigned char>(trial.Position(j));
            p.mUnknown3C=trial.PlayerDLC(j);
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        session=trial.Host()?GameSessionManager::Create(game,27):GameSessionManager::Create();
        host.session=session.get();
        host.controller=trial.Controller();
        host.currentSession=[](const GameSessionManager*) { return trial.Current(); };
        host.localize=Loc;
        host.dialog=[](const DialogRequest& r) {
            Check(!r.labels[1] && !r.labels[2] && !r.callbacks[0] && !r.callbacks[1] &&
                  !r.callbacks[2] && !r.tutorial && !r.waiting);
            Dialog(r.text,r.labels[0],r.pause);
        };
        host.submitGame=[](const GSMGameData& game,U player) {
            Submit(game.mUnknown14,player,U(game.mPlayers.size()));
        };
        host.startPreload=[&](const auto& task) {
            Check(menu.preload==task && task->Status()==BackgroundStatus::Pending);
            Queued();
        };
        host.launchSession=Launch;
    }
    bool Request() { return menu.RequestLaunch(); }
    bool Pending() const { return menu.preload!=nullptr; }
};
} // namespace skirmishlaunch
int main(int argc,char** argv) {
    return skirmishlaunch::Run<skirmishlaunch::Native>(argc,argv);
}
