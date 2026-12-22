#include "skirmishinput_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/UIDialog.h"

namespace skirmishinput {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::Element items[Count];
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        GSMGameData game;
        for (U j=0;j<8;++j) if (trial.Seat(j)) {
            GSMPlayerData player;
            player.mUnknown10=50+j;
            player.mUnknown28=static_cast<unsigned char>(j);
            player.mUnknown2B=trial.Observer(j);
            game.mPlayers.emplace(player.mUnknown28,player);
        }
        session=GameSessionManager::Create(game,50);
        host.session=session.get();
        host.openExclusions=ShowExclusions;
        host.requestLaunch=Start;
        host.localize=Loc;
        host.requestTrim=Leave;
        host.mainMenu=Main;
        host.sendChat=Sent;
        host.clearEdit=[](ui::Element& e) { Check(e.style.text.empty());Cleared(); };
        host.dialog=[](const DialogRequest& request) {
            Check(request.callbacks[0] && !request.callbacks[1] && !request.callbacks[2] &&
                  !request.tutorial && !request.waiting && !request.labels[2]);
            Dialog(request.text,request.labels[0],request.labels[1],request.pause);
            if (trial.i&256) request.callbacks[0]();
        };
        menu.menu=&scene;
        menu.multiplayer=trial.Multiplayer();
        menu.loaded=true;
        menu.mapList.selected=-1;
        for (int j=0;j<Count;++j) {
            items[j].name=Name(j);
            if (trial.Has(j)) scene.AddLayer(items[j]);
        }
        items[Edit].style.text=trial.Text();
    }
    void Act(Action action,int key,int source=Source) {
        constexpr SkirmishAction handlers[]{SkirmishAction::CancelDropdown,SkirmishAction::Launch,
            SkirmishAction::MapSelect,SkirmishAction::CheckSubmitChat,SkirmishAction::Back,
            SkirmishAction::ShowExclusions,SkirmishAction::GameTypeOptions};
        for (int j=0;j<Count;++j) items[j].visible=trial.Visible(j);
        menu.active=action==Chat && trial.Active();
        MauiEvent event;
        event.type=EMauiEventType(trial.Type());
        event.keyCode=key;
        bool result=menu.Dispatch(handlers[action],items[source],event,trial.Argument());
        Mask mask{};
        for (int j=0;j<Count;++j) if (items[j].visible) mask[j/32]|=1u<<(j%32);
        auto* last=menu.dropdownSource;
        Status(result,last==&items[Source]?1:last==&items[Other]?2:0,mask,items[Edit].style.text.c_str());
    }
};
} // namespace skirmishinput
int main(int argc,char** argv) {
    return skirmishinput::Run<skirmishinput::Native>(argc,argv);
}
