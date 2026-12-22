#include "skirmishstarts_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/UISceneTextures.h"

namespace skirmishstarts {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::SceneTextures queue;
    ui::Element names[rows],rings[images];
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        GSMGameData game;
        game.mUnknown24=static_cast<unsigned char>(trial.SlotCount());
        game.mUnknown80=static_cast<unsigned char>(trial.Capacity());
        game.mSpawn=trial.Spawn();
        for (U j=0;j<rows;++j) {
            GSMPlayerData player;
            player.mUnknown10=19+j;
            player.mUnknown28=static_cast<unsigned char>(j);
            player.mUnknown2A=trial.Human(j);
            player.mUnknown2B=trial.Observer(j);
            player.mUnknown35=static_cast<unsigned char>(trial.Pos(j));
            game.mPlayers.emplace(player.mUnknown28,player);
            names[j].name=Label(j);
            names[j].style.color=0xffabcdef;
            scene.AddLayer(names[j]);
        }
        for (U j=0;j<images;++j) if (trial.Ring(j)) {
            rings[j].name=Image(j);
            scene.AddLayer(rings[j]);
        }
        session=GameSessionManager::Create(game,19);
        host.session=session.get();
        host.currentSession=[](const GameSessionManager*) { return trial.Valid(); };
        host.controller=trial.Controller();
        host.textures=&queue;
        queue.collecting=true;
        host.submitPlayer=[](const GSMPlayerData& p) {
            Submit(p.mUnknown10,p.mUnknown2A,p.mDifficulty.c_str());
        };
        menu.menu=&scene;
        menu.active=trial.Active();
        menu.localIndex=trial.Selected();
    }
    void Starts(U selected) { menu.ShowStarts(selected); }
    void Apply() {
        GSMPlayerData player;
        Check(menu.ReadPlayer(int(trial.Target()),player));
        player.mUnknown29=static_cast<unsigned char>(trial.Faction());
        player.mUnknown40=trial.Name();
        player.mDifficulty=trial.Empty()?"":"hard";
        menu.ApplyPlayer(player);
    }
    void DumpState() {
        GSMGameData game;
        session->ReadGame(game);
        Dump(menu.localIndex,U(menu.names.names.size()),U(game.mPlayers.size()));
        for (const auto& e:names) std::printf(" %08x",e.style.color);
        std::printf(" ");
        for (const auto& e:rings) std::putchar(Texture(e.style.textures[0]));
        std::printf(" ");
        for (const auto& name:queue.Names()) std::putchar(Texture(name));
        queue.ClearPending();
    }
};
} // namespace skirmishstarts
int main(int argc,char** argv) {
    return skirmishstarts::Run<skirmishstarts::Native>(argc,argv);
}
