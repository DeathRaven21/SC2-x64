#include "exclusions_fixture.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishExclusions.h"
extern "C" {
#include <lua.h>
}

namespace exclusions {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishExclusionsHost host;
    std::unique_ptr<SkirmishExclusions> state;
    std::shared_ptr<GameSessionManager> manager;
    ui::Scene panel;
    ui::Element controls[Count];
    ui::Element* focus=nullptr;
    bool multiplayer=false;
    int Id(const ui::Element* p) const { return p?int(p-controls):-1; }
    Native() {
        Check(!vm.Run(setup,"@init"));
        for (int j=0;j<Count;++j) {
            auto& c=controls[j];
            c.name=Name(j);
            if (Parent(j)>=0) c.SetParent(&controls[Parent(j)]);
            if (j>=Selection && j<Key) {
                c.kind=ui::Kind::Button;
                int y=(j-Selection)*37;
                c.rect={20,y,220,y+31};
            }
        }
        host.lua=vm.Get();
        host.multiplayer=&multiplayer;
        host.load=[&](const char* alias,const char* name) { mainmenu::Load(alias,name);return &panel; };
        host.bind=[](const char* name,ExclusionAction id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.focus=[&](ui::Element* e) { focus=e; Focus(Id(e)); };
        host.currentFocus=[&] { return focus; };
        host.refresh=[&](ui::Element& e) { Refresh(Id(&e),e.checked); };
        host.localize=Lookup;
        host.optionHelp=[](int row) { Help(row);return "some unused option help"; };
        host.announce=Announce;
        host.submitGame=[&](const GSMGameData& game,U index) {
            Check(&game==&state->game && game.mPlayers.size()==1);
            Submit(index,game.mUnknown84.c_str(),game.mPlayers.begin()->second.mUnknown2D);
            Rules();
        };
        host.refreshOptions=Options;
    }
    void Start() {
        Check(!vm.Run(trial.Script(),"@case"));
        manager=GameSessionManager::Create();
        if (trial.Host()) Update(false);
        host.session=manager.get();
        host.controller=trial.Controller();
        multiplayer=trial.MP();
        panel=ui::Scene{};
        panel.visible=trial.Shown();
        panel.active=trial.Active();
        focus=&controls[Prior];
        for (int j=0;j<Count;++j) {
            auto& e=controls[j];
            e.style.text="initial";
            e.visible=trial.Visible(j);
            e.checked=trial.Checked(j);
            e.selectionIndex=trial.Index(j);
            if (trial.Has(j)) panel.AddLayer(e);
        }
        state=std::make_unique<SkirmishExclusions>(host);
    }
    void Update(bool latest) {
        GSMGameData game;
        for (U j=0;j<trial.Size();++j) if (trial.Include(j,latest)) game.mOptions.insert(Rule(j));
        game.mUnknown84=latest?"current":"original";
        GSMPlayerData player;
        player.mUnknown10=trial.Id();
        manager->Host(game,player);
    }
    void Activate(bool yes) { state->Activate(yes); }
    bool Dispatch(int id,Input e,const char* arg) {
        MauiEvent event;
        event.type=EMauiEventType(e.type);
        event.axis=EMauiJoystickAxis(e.axis);
        event.button=EMauiJoystickButton(e.button);
        event.joystickX=e.x;event.joystickY=e.y;
        event.sampleX=e.sampleX;event.sampleY=e.sampleY;
        return state->Dispatch(ExclusionAction(id),event,arg);
    }
    void Flags() {
        Check(!lua_gettop(vm.Get()));
        exclusions::Flags(panel.visible,state->active,state->initialized,Id(focus),Id(state->previous),
                          Id(state->selected),state->offset,state->count);
    }
    bool Visible(int j) { return controls[j].visible; }
    bool Checked(int j) { return controls[j].checked; }
    const char* Label(int j) { return controls[j].style.text.c_str(); }
    void Rules() { for (auto& key:state->game.mOptions) std::printf(" +%s",key.c_str()); }
    void Stop() { state.reset();manager.reset(); }
};
} // namespace exclusions

int main(int argc,char** argv) { return exclusions::Run<exclusions::Native>(argc,argv); }
