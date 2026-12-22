#include "skirmishstate_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/SkirmishPlayerMenu.h"
#include "../src/moho/SkirmishExclusions.h"
#include "../src/moho/CustomAIMenu.h"

namespace skirmishstate {
using namespace Moho;
struct Native {
    ui::Scene scene;
    ui::Element control;
    std::shared_ptr<GameSessionManager> session=GameSessionManager::Create();
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    SkirmishPlayerMenuHost selector;
    SkirmishPlayerMenu player{selector};
    SkirmishExclusionsHost ex;
    SkirmishExclusions exclusions{ex};
    UICustomAI::Host custom;
    UICustomAI::Menu ai{custom};
    void Start() {
        host.controller=trial.Flag(0);
        host.displayMap=[this] { Display(lobby.name.c_str()); };
        host.session=trial.Flag(1)?session.get():nullptr;
        lobby.refreshMap=trial.Flag(2);
        lobby.refreshSlots=trial.Flag(3);
        lobby.menu=trial.Flag(4)?&scene:nullptr;
        lobby.active=trial.Flag(5);
        lobby.controllerRow=trial.Row();
        lobby.controllerFocus=trial.Flag(6)?&control:nullptr;
        lobby.triggerBlocked=trial.Flag(7);
        lobby.changed=trial.Flag(8);
        lobby.multiplayer=trial.Flag(9);
        lobby.name=trial.Map();
        lobby.localIndex=trial.i;
        player.menu=trial.Flag(10)?&scene:nullptr;
        player.active=trial.Flag(11);
        ex.unbind=mainmenu::Drop;
        ex.remove=mainmenu::Remove;
        exclusions.active=trial.Flag(12);
        exclusions.initialized=trial.Flag(13);
        exclusions.selected=trial.Flag(14)?&control:nullptr;
        exclusions.count=trial.Count();
        exclusions.offset=trial.Offset();
        ai.open=trial.Flag(15);
    }
    void Dump() {
        Pending(true,host.session!=nullptr,lobby.refreshMap,lobby.refreshSlots);
        Controls(lobby.menu,lobby.active,lobby.controllerRow,lobby.controllerFocus,
                 lobby.triggerBlocked,lobby.changed,lobby.multiplayer);
        Popups(player.menu,player.active,exclusions.active,ai.open,exclusions.selected,
               exclusions.offset,exclusions.count);
        State(lobby.localIndex,lobby.triggerBlocked,exclusions.active,exclusions.initialized);
    }
    void Change() {
        bool ok=lobby.RequestMapRefresh();
        Pending(ok,host.session!=nullptr,lobby.refreshMap,lobby.refreshSlots);
        lobby.refreshMap=false;
        ok=lobby.SetSession(trial.Flag(1)?nullptr:session.get());
        Pending(ok,host.session!=nullptr,lobby.refreshMap,lobby.refreshSlots);
        lobby.RefreshMapPreview();
        lobby.ClearHighlight();
        lobby.triggerBlocked=false;
        exclusions.Shutdown();
        if (trial.Flag(16)) exclusions.Shutdown();
    }
};
} // namespace skirmishstate
int main(int argc,char** argv) {
    return skirmishstate::Run<skirmishstate::Native>(argc,argv);
}
