#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/HudButtons.h"
#include "../src/moho/UISceneConsole.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudbuttons_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n,ui::SceneRuntime& scenes) {
    ButtonTrial trial{n};
    SelectionCase plan(n);
    UserUnit units[25];
    Native driver(grid,rules);
    driver.view.army=plan.focus;
    ui::ConstructionHost host;
    host.controller=true;
    ui::ConstructionController panel(host);
    for (U i=0;i<=plan.count;++i) {
        U ordinal=i==plan.count?(n/5)%10:plan.ordinal[i];
        auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(ordinal));
        auto& unit=units[i];
        unit.mId={i+12};
        unit.mBlueprint=bp;
        unit.mUnitVariable.mAttributes.mBlueprint=bp;
        if (i==plan.count) break;
        driver.view.selected.try_emplace(i+12,&unit);
    }
    auto& client=driver.orders;
    if (n%7) client.cursorTarget.Set(units+plan.count);
    ui::HudControllerHost base{scenes};
    ui::HudController hud{base};
    hud.blocked=trial.Blocked();
    base.objectives.requested=trial.Open();
    base.objectives.activate=[](bool on){ EventMark('O',on); };
    GSMGameData game;
    game.mUnknownDD=trial.Session()==2;
    GameSessionManager session{game,0};
    ui::ConstructionInput input{panel,client};
    input.presentation.radial=[](UserUnit*,unsigned){ EventMark('P');return true; };
    ui::HudButtons buttons{hud,base.objectives};
    buttons.construction=&input;
    buttons.current=[&] { EventMark('S');return trial.Session()?&session:nullptr; };
    buttons.toggleScoreboard=[] { EventMark('B'); };
    buttons.menu=[](bool on){ EventMark('M',on); };
    buttons.station=[&](bool selected){ EventMark('R',selected);return trial.Station(selected); };
    buttons.openResearch=[] { EventMark('T'); };
    MauiEvent event;
    event.type=EMauiEventType(trial.Type());
    event.button=EMauiJoystickButton(trial.Button());
    std::printf("%u",n);
    bool handled=buttons.Handle(event);
    Result(handled,base.objectives.requested);
    client.cursorTarget.Set(nullptr);
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    uiscene::Memory io;
    Moho::ui::SceneDisplay display;
    Moho::ui::SceneRuntime scenes{io,display};
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i,scenes);
}
