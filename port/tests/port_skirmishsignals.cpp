#include "skirmishsignals_fixture.h"
#include "../src/moho/SkirmishMenu.h"

namespace skirmishsignals {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    ui::Element chat;
    ui::Scene scene;
    GameSessionManager session;
    GSMPlayerData player;
    std::unique_ptr<SkirmishMenu> menu;
    bool transitioning=true;
    Native() {
        host.session=&session;
        host.controller=trial.Controller();
        host.transitioning=&transitioning;
        host.gameEnded=[] { std::printf(" ended"); };
        host.bind=[](const char* name,SkirmishAction action) { mainmenu::Add(name,U(action)); };
        host.unbind=mainmenu::Drop;
        host.currentSession=[](const GameSessionManager*) { Current();return true; };
        host.sendChat=Sent;
        host.localize=Localize;
        host.focus=[](ui::Element* p) { Check(!p);std::printf(" unfocus"); };
        host.scrollBottom=[](ui::Element& item) { Bottom(item.style.text.c_str()); };
        player.mUnknown10=42;
        player.mUnknown2A=trial.Disconnect();
        player.mUnknown40=trial.Player();
        if (trial.Hosting()) session.Host(GSMGameData{},player);
        chat.name="label_chat_area";
        chat.style.text=trial.Initial();
        if (trial.Label()) scene.AddLayer(chat);
        menu=std::make_unique<SkirmishMenu>(host);
        menu->menu=&scene;
        menu->loaded=true;
    }
    void Actions(bool add) { menu->Actions(add); }
    void Listen(bool add) { menu->SessionEvents(add); }
    void Submit() { menu->SubmitChat(trial.Message()); }
    U Notify(int kind) {
        menu->refreshMap=menu->refreshSlots=false;
        GameSessionManager::Event event(kind);
        event.player=&player;
        event.text=trial.Message();
        auto n=U(session.Listeners(kind).size());
        Check(session.Notify(event));
        return n;
    }
    void Dump() {
        Status(menu->refreshMap,menu->refreshSlots,menu->launchPending,menu->connectionLost,
               menu->kicked,transitioning);
    }
    ~Native() {
        menu.reset();
        auto text=chat.style.text;
        session.NotifyRemoved(player,0);
        Check(text==chat.style.text);
    }
};
} // namespace skirmishsignals
int main(int argc,char** argv) {
    return skirmishsignals::Run<skirmishsignals::Native>(argc,argv);
}
