#include "skirmishchoices_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishchoices {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishSetup setup;
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::Element items[5];
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    Native() {
        Check(!vm.Run(script,"@choices"));
        setup.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        lobby.names.Load(vm.Get());
        GSMGameData game;
        game.mUnknown80=0;
        for (U j=0;j<3;++j) {
            GSMPlayerData p;
            p.mUnknown10=19+j;
            p.mUnknown28=static_cast<unsigned char>(j);
            p.mUnknown1C=int(j);
            p.mUnknown20=int(6-j);
            p.mUnknown24=int(j+2);
            p.mUnknown29=static_cast<unsigned char>(trial.Race(j));
            p.mUnknown2A=trial.Human(j);
            p.mUnknown2B=trial.Observer(j);
            p.mUnknown34=trial.Any(j);
            p.mUnknown40="Older name";
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        session=GameSessionManager::Create(game,19);
        host.lua=vm.Get();
        host.session=session.get();
        host.catalog=&setup;
        host.random=Random;
        host.showStarts=Show;
        host.submitPlayer=[](const GSMPlayerData& p) {
            Player(p.mUnknown10,p.mUnknown24,p.mUnknown1C,p.mUnknown20,p.mUnknown29,p.mUnknown34,
                   p.mUnknown40.c_str(),p.mDifficulty.c_str());
        };
        lobby.menu=&scene;
        lobby.playerList.selected=trial.Selected();
        for (U j=0;j<5;++j) {
            items[j].name=names[j];
            items[j].userData=int(trial.Seat()+1);
            items[j].visible=true;
            if (trial.Has(j)) scene.AddLayer(items[j]);
        }
    }
    void Choose() {
        constexpr SkirmishAction handlers[]{SkirmishAction::AISelect,SkirmishAction::TeamSelect,
            SkirmishAction::ColorSelect,SkirmishAction::FactionSelect};
        MauiEvent event;
        event.keyCode=trial.Key();
        bool result=lobby.Dispatch(handlers[trial.Choice()],items[4],event,trial.Argument());
        U visible=0;
        for (U j=0;j<5;++j) if (items[j].visible) visible|=1u<<j;
        State(result,visible);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishchoices
int main(int argc,char** argv) {
    return skirmishchoices::Run<skirmishchoices::Native>(argc,argv);
}
