#include "skirmishframe_fixture.h"
#include "../src/moho/SkirmishMenu.h"

namespace skirmishframe {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::Element items[Count];
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        for (U j=0;j<Count;++j) {
            auto& item=items[j];
            item.name=controls[j];
            item.visible=trial.Visible(j);
            item.style.text="initial";
            item.style.color=0xffabc123;
            scene.AddLayer(item);
        }
        GSMGameData game;
        if (trial.Options()) game.mOptions.insert("option");
        for (U j=0;j<2;++j) {
            GSMPlayerData player;
            player.mUnknown10=j?21:17;
            player.mUnknown28=static_cast<unsigned char>(j);
            player.mUnknown2A=trial.Active(player.mUnknown10);
            game.mPlayers.emplace(player.mUnknown28,player);
            if (trial.Level(j)>0) menu.levels[j]=trial.Level(j);
        }
        session=GameSessionManager::Create(game,17);
        host.controller=trial.Controller();
        host.session=session.get();
        host.currentSession=[](const GameSessionManager*) { return trial.Valid(); };
        host.requestTrim=Cancel;
        host.launchSession=[](bool force) { Launch(force);return true; };
        host.mainMenu=MainMenu;
        host.localize=Localize;
        host.warning=Warning;
        host.refreshPlayers=RefreshPlayers;
        host.syncMap=SyncMap;
        host.displayOptions=[](const GSMGameData& data) { DisplayOptions(U(data.mOptions.size())); };
        host.hasVoice=HasVoice;
        host.muted=Muted;
        host.ping=Ping;
        host.prepare=Texture;
        host.refresh=[](ui::Element& item) { Refresh(item.name.c_str()); };
        menu.menu=&scene;
        menu.loaded=true;
        menu.multiplayer=trial.Multiplayer();
        menu.connectionLost=trial.Lost();
        menu.kicked=trial.Kicked();
        menu.launchPending=trial.Launch();
        menu.refreshMap=trial.RefreshMap();
        menu.refreshSlots=trial.RefreshSlots();
    }
    void Speaking() { if (trial.Valid()) menu.Speaking(trial.Speaking()); }
    void Frame(float elapsed) { menu.Update(elapsed); }
    void Leave() { menu.Leave(); }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].visible) mask|=1u<<j;
        State(menu.connectionLost,menu.kicked,menu.launchPending,menu.refreshMap,menu.refreshSlots,
              Bits(menu.voiceElapsed),Bits(menu.pingElapsed),mask);
        for (U j=0;j<2;++j) Label(items[j].style.text,items[j].style.color);
        for (const auto& pair:menu.levels) Level(pair.first,Bits(pair.second));
    }
};
} // namespace skirmishframe
int main(int argc,char** argv) {
    return skirmishframe::Run<skirmishframe::Native>(argc,argv);
}
