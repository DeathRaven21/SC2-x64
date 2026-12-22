#include "skirmishmenu_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishmenu {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishMenuHost host;
    SkirmishSetup catalog;
    std::unique_ptr<SkirmishMenu> state;
    ui::Scene screen;
    ui::Element controls[Count];
    Native() {
        host.lua=vm.Get();
        host.load=[&](const char* alias,const char* name) { mainmenu::Load(alias,name);return &screen; };
        host.remove=mainmenu::Remove;
        host.preload=Movie;
        host.transitions.hide=[&](ui::Scene& s) {
            Check(&s==&screen && s.active && !s.visible);
            mainmenu::Transition(false);
        };
        host.refresh=[](ui::Element& e) { Check(!e.buttonState);Refresh(e.name.c_str()); };
        host.localize=Lookup;
        host.preferenceInt=Integer;
        host.catalog=&catalog;
        Check(!vm.Run(script,"@settings"));
    }
    void Start() {
        state=std::make_unique<SkirmishMenu>(host);
        Check(!state->menu && !state->initialized && !state->loaded && !state->active);
        host.controller=trial.Controller();
        host.preferenceText=trial.Preferences()?Preference:nullptr;
        Check(!vm.Run("build("+std::to_string(trial.i)+")","@case"));
        catalog.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        screen=ui::Scene{};
        screen.visible=trial.Visible();
        screen.active=trial.Active();
        for (int j=0;j<Count;++j) {
            auto& item=controls[j];
            item.name=Name(j);
            item.visible=true;
            item.buttonState=j>=8 && j<12 && trial.Pressed(j);
            if (trial.Has(j)) screen.AddLayer(item);
        }
        state->Initialize();
        Check(state->initialized && state->menu==&screen);
        state->preload=std::make_shared<CBackgroundTask>("pending",[](CBackgroundTaskControl&){ return true; });
        if (trial.i&8) Check(state->PreloadMovies() && !state->preload);
    }
    void Levels() {
        for (U j=0;j<trial.i%11;++j) state->levels[int(j)-6]=float(j)*.5f;
        auto first=state->CopyLevels();
        auto values=first;
        first.clear();
        state->levels.clear();
        for (auto [id,value]:values) {
            U bits;
            std::memcpy(&bits,&value,4);
            Level(id,bits);
        }
    }
    void Load() {
        state->active=true;
        state->dropdownSource=&controls[0];
        state->slots[99]=true;
        state->name="test name to be cleared";
        state->LoadOptions();
        Check(state->loaded && !state->active && state->name.empty() && !lua_gettop(vm.Get()));
        Check(state->names.names.size()==3 && state->names.Group(0).size()==2);
    }
    void Dump() {
        for (const auto& o:state->options) {
            Check(o.values.capacity()==o.values.size());
            Option(o.selected,o.initial,o.index);
            for (const auto* text:{&o.label,&o.help,&o.key,&o.pref,&o.controllerOverride}) ItemText(*text);
            for (const auto& choice:o.values) {
                ItemText(choice.key);ItemText(choice.name);ItemText(choice.help);
            }
        }
        for (const auto& text:state->playerList.items) ItemText(text);
        for (auto [key,value]:state->slots) Slot(key,value);
        U hidden=0,pressed=0;
        for (int j=0;j<Count;++j) {
            if (!controls[j].visible) hidden|=1u<<j;
            if (controls[j].buttonState) pressed|=1u<<j;
        }
        Check(!state->dropdownSource || state->dropdownSource==&controls[0]);
        Status(screen.visible,hidden,pressed,state->contextY==&controls[Context],state->dropdownSource?97:0);
    }
    void Stop() {
        state->Shutdown();
        Check(!state->initialized && !state->loaded && state->options.empty() && !state->preload);
        state.reset();
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishmenu
int main(int argc,char** argv) { return skirmishmenu::Run<skirmishmenu::Native>(argc,argv); }
