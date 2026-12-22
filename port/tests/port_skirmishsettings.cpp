#include "skirmishsettings_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishsettings {
using namespace Moho;
static void Submit(const GSMGameData& g,unsigned id) {
    U ready=0;
    for (auto& pair:g.mPlayers) if (pair.second.mUnknown2D) ready|=1u<<pair.first;
    Game(id,ready,g.mVictory.c_str(),g.mUnitCap,g.mSpawn.c_str(),g.mUnknown138.c_str(),
         g.mUnknown100.c_str(),g.mUnknownD8,g.mUnknownDC,g.mUnknownD0,g.mUnknown154,
         g.mUnknown11C.c_str(),g.mUnknown1B7);
}
struct Native {
    ScriptState vm;
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::Element chat,context,mic[8];
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    bool dlc=trial.DLC();
    GSMGameData game;
    Native() {
        Check(!vm.Run(script,"@settings"));
        Check(!vm.Run(("build("+std::to_string(trial.i)+")").c_str(),"@build"));
        game.mUnknownD8=trial.Speed();
        game.mUnknownDC=trial.Adjustable();
        game.mUnknown1B7=!dlc;
        for (U j=0;j<4;++j) {
            GSMPlayerData p;
            p.mUnknown10=19+j;
            p.mUnknown28=static_cast<unsigned char>(j);
            p.mUnknown2D=trial.Ready(j);
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,19);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.lua=vm.Get();
        host.session=session.get();
        host.controller=trial.Controller();
        host.dlcEnabled=&dlc;
        host.localize=Localize;
        host.sendChat=Message;
        host.scrollBottom=[](ui::Element& item) { Chat(item.style.text); };
        host.submitGame=Submit;
        lobby.menu=&scene;
        lobby.multiplayer=trial.Multi();
        for (U j=0;j<8;++j) {
            mic[j].name="p"+std::to_string(j+1)+"_micon";
            scene.AddLayer(mic[j]);
        }
        context.name="g_context_y";
        scene.AddLayer(context);
        chat.name="label_chat_area";
        chat.style.text=trial.Existing()?"Previous":"";
        if (trial.Label()) scene.AddLayer(chat);
        lobby.LoadOptions();
        for (U j=0;j<lobby.options.size();++j)
            if (!(trial.Active()&(1u<<j))) lobby.options[j].key="skip";
    }
    void Apply() {
        lobby.ApplyOptions(game,trial.Initial());
        Submit(game,0);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishsettings
int main(int argc,char** argv) {
    return skirmishsettings::Run<skirmishsettings::Native>(argc,argv);
}
