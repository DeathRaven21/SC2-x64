#include "skirmishpad_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/SkirmishPlayerMenu.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishpad {
using namespace Moho;
static lua_State* lua;
static SkirmishSetup catalog;
struct Native {
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::Element items[Count],group;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    SkirmishPlayerMenuHost editorHost;
    SkirmishPlayerMenu editor{editorHost};
    Native() {
        GSMGameData game;
        game.mUnknown80=4;
        for (U j=0;j<4;++j) {
            GSMPlayerData p;
            p.mUnknown10=19+j;
            p.mUnknown28=p.mUnknown35=static_cast<unsigned char>(j);
            p.mUnknown2A=trial.Human(j);
            if (p.mUnknown2A) ++game.mUnknown25;
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,19);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.lua=lua;
        host.session=session.get();
        host.catalog=&catalog;
        host.controller=true;
        host.backSound=Sound;
        host.refresh=[](ui::Element& item) { Refresh(item.name.c_str(),item.buttonState); };
        host.selectionSound=Sound;
        host.openExclusions=Exclusions;
        host.requestLaunch=Launch;
        host.requestTrim=Leave;
        host.mainMenu=Main;
        host.showStarts=ShowStarts;
        host.selectSeat=Seat;
        host.displayMap=Map;
        host.submitGame=[](const GSMGameData& g,U id) {
            Submit(id,g.mUnknown48.c_str(),g.mUnknown64.c_str());
        };
        host.submitPlayer=[](const GSMPlayerData& p) { Start(p.mUnknown10,p.mUnknown35); };
        host.applyOptions=[&](GSMGameData&,bool initial) {
            Check(!initial);
            Options(lobby.options[0].selected,lobby.options[1].selected);
        };
        host.displayOptions=[](const GSMGameData&) {};
        host.dialog=[](const DialogRequest& request) {
            Check(request.callbacks[0] && request.pause);
            Dialog();
        };
        host.playerOptions=&editor;
        editorHost.controller=true;
        editorHost.skirmish=&lobby;
        editorHost.load=[&](const char*,const char*) { return &scene; };
        editorHost.display=[&] { Popup(editor.mode,editor.player.mUnknown10,editor.added); };
        for (U j=0;j<Count;++j) {
            auto& item=items[j];
            item.name=trial.Name(j);
            item.visible=true;
            int y=j==Target?40:140;
            item.rect={0,y,120,y+30};
            item.selectionIndex=int(trial.Index());
            if (j!=Context) item.SetParent(&group);
            scene.AddLayer(item);
        }
        lobby.menu=&scene;
        lobby.LoadOptions();
        lobby.controllerFocus=&items[Origin];
        lobby.controllerRow=int(trial.Row());
        lobby.triggerBlocked=trial.Blocked();
        lobby.multiplayer=trial.Multi();
        lobby.map=&catalog.Maps()[trial.InitialMap()];
        lobby.localIndex=19+trial.Row()-4;
    }
    void Input() {
        MauiEvent event;
        event.type=EMauiEventType(trial.Type());
        event.button=EMauiJoystickButton(trial.Pressed());
        event.axis=EMauiJoystickAxis(trial.Axis());
        event.joystickX=std::int16_t(trial.X());
        event.joystickY=std::int16_t(trial.Y());
        event.sampleY=std::int16_t(trial.SampleY());
        event.trigger=static_cast<unsigned char>(trial.Trigger());
        auto action=trial.Button()?SkirmishAction::Button:SkirmishAction::Analog;
        bool result=lobby.Dispatch(action,items[Origin],event,"pad action argument");
        U mask=0;
        GSMGameData game;
        session->ReadGame(game);
        for (auto& pair:game.mPlayers) mask|=1u<<pair.first;
        State(result,lobby.controllerRow,lobby.triggerBlocked,lobby.localIndex,mask);
        Check(!lua_gettop(lua));
    }
};
} // namespace skirmishpad
int main(int argc,char** argv) {
    using namespace skirmishpad;
    Moho::ScriptState vm;
    Check(!vm.Run(script,"@pad"));
    skirmishpad::lua=vm.Get();
    catalog.Load(vm.Get(),{Path(0),Path(1),Path(2)},Moho::SkirmishSetup::MatchPools{});
    Check(catalog.Maps().size()==3 && catalog.AI().size()==2);
    return Run<Native>(argc,argv);
}
