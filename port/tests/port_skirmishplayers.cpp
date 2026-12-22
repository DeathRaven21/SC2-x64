#include "skirmishplayers_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/MauiEvent.h"

namespace skirmishplayers {
using namespace Moho;
struct Native {
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::Element items[Count],source;
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        GSMGameData game;
        game.mUnknown80=static_cast<unsigned char>(trial.Capacity());
        for (U j=0;j<4;++j) {
            GSMPlayerData player;
            player.mId=trial.Id(j);
            player.mUnknown10=57+j;
            player.mUnknown28=static_cast<unsigned char>(trial.Seat(j));
            player.mUnknown2A=trial.Human(j);
            player.mUnknown2B=!j && trial.Observer();
            player.mUnknown2D=trial.IsReady(j);
            player.mUnknown35=static_cast<unsigned char>(trial.Position(j));
            game.mPlayers.emplace(static_cast<unsigned char>(j),player);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,57);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.session=session.get();
        host.controller=trial.Controller();
        host.localize=Loc;
        host.prepare=Texture;
        host.refresh=[](const ui::Element& e) { Refresh(e.name.c_str()); };
        host.submitPlayer=[](const GSMPlayerData& p) {
            Submit(p.mUnknown10,p.mUnknown28,p.mUnknown35,p.mUnknown2D);
        };
        host.setMuted=Muted;
        host.recording=Recording;
        host.testPing=TestPing;
        host.observe=ObserveRequest;
        host.showStarts=Starts;
        if (trial.Overlay()) host.showProfile=Profile;
        menu.menu=&scene;
        menu.localIndex=trial.Selected();
        menu.voice=trial.VoiceOn();
        menu.multiplayer=trial.Multiplayer();
        for (U j=0;j<Count;++j) {
            items[j].name=names[j];
            items[j].visible=trial.Visible(j);
            scene.AddLayer(items[j]);
        }
    }
    void ReadSeat(int index) {
        GSMPlayerData p;
        p.mUnknown10=9000;
        bool ok=menu.ReadPlayer(index,p);
        Read(ok,p.mUnknown10,p.mUnknown28,p.mUnknown35);
    }
    std::string Name(unsigned char i) { return menu.PositionName(i); }
    void Step(int index,bool next) { menu.StepStart(index,next); }
    void Act(Action a,int index,int key) {
        constexpr SkirmishAction handlers[]{SkirmishAction::SelectFlag,SkirmishAction::MuteToggle,
            SkirmishAction::ToggleVoice,SkirmishAction::TestPing,SkirmishAction::SetPlayerReady,
            SkirmishAction::ObserveButton,SkirmishAction::SelectAvatar};
        source.selectionIndex=index;
        source.checked=trial.Checked();
        MauiEvent event;
        event.keyCode=key;
        Check(menu.Dispatch(handlers[a],source,event,"player source event"));
    }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].visible) mask|=1u<<j;
        State(menu.localIndex,menu.voice,mask,U(menu.slots.size()));
    }
};
} // namespace skirmishplayers
int main(int argc,char** argv) {
    return skirmishplayers::Run<skirmishplayers::Native>(argc,argv);
}
