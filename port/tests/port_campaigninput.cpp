#include "campaignmenu_native.h"
#include "campaigninput_fixture.h"

namespace campaigninput {
using namespace Moho;
struct Native : campaignmenu::Native {
    ui::Scene backdrop;
    bool navigation=false;
    Native() {
        host.navigation=&navigation;
        host.evict=Evict;
        host.play=Cue;
        host.backSound=Back;
        host.tooltip=Localize;
        host.focus=[](auto* e) { Check(e && e->name=="rs_menu_wheel");std::printf(" focus"); };
        host.check=[](auto& e) { Check(e.checked && e.name==names[Marker]);std::printf(" check"); };
        host.transitions.show=[&](auto& s) { Check(&s==&screens[1]);std::printf(" show"); };
        host.launch=[] { std::printf(" launch"); };
        host.activate=[](bool active) { Check(!active);std::printf(" off"); };
        host.mainMenu=[](bool active) { Check(active);std::printf(" main"); };
        host.savedGames=[](int mode,bool campaign,bool active) {
            Check(mode==1 && campaign && active);
            std::printf(" load");
        };
        host.refreshDifficulty=[&] { Refresh(state.difficulty); };
        host.selectOperation=[&](int requested) { Select(state.index,requested); };
        host.selectFaction=[](const auto& arg) { Faction(arg.c_str()); };
    }
    void Verify() {
        Trial t{trial.i};
        std::vector<std::string> controls[3];
        if (trial.Wheel()) controls[1].push_back("rs_menu_wheel");
        for (int j=0;j<Count;++j) if (t.Has(j))
            controls[j==Rings?2:j==Tooltip?1:0].push_back(names[j]);
        ui::Scene* scenes[]{screens,screens+1,&backdrop};
        for (int j=0;j<3;++j) campaignmenu::Panel(*scenes[j],controls[j]);
        ui::Element* nodes[Count]{};
        for (int j=0;j<Count;++j) {
            auto* e=nodes[j]=scenes[j==Rings?2:j==Tooltip?1:0]->Find(names[j]);
            if (e) e->visible=(t.i>>j)&1;
        }
        if (nodes[Marker]) nodes[Marker]->checked=t.Marked();
        host.backdrop=t.i%4?&backdrop:nullptr;
        screens[0].visible=true;screens[1].visible=false;
        for (int j=0;j<2;++j) screens[j].active=trial.Active(j);
        state.selection=screens+1;
        navigation=true;
        state.skipNIS=t.i&2;
        state.faction=t.Faction();
        state.difficulty=t.i%5;
        state.index=int(t.i%6);
        if (t.i%4) state.sounds["highlight"]="test highlight";
        for (U a=0;a<13;++a) {
            MauiEvent event;
            event.type=EMauiEventType(t.Type(a));event.keyCode=t.Key();
            event.axis=EMauiJoystickAxis(t.Axis());event.joystickX=std::int16_t(t.Stick());
            event.button=EMauiJoystickButton(t.Button());
            const bool accepted=state.Dispatch(CampaignAction(a),event,nodes[Source],t.Arg(a));
            if (a==4 && nodes[Tooltip]) Text(nodes[Tooltip]->style.text.c_str());
            Result(a,accepted);
        }
        U mask=0;
        for (int j=0;j<Count;++j) if (nodes[j] && nodes[j]->visible) mask|=1u<<j;
        Finish(mask,nodes[Marker] && nodes[Marker]->checked,state.skipNIS,navigation,
               screens[0].visible,screens[1].visible);
    }
};
} // namespace campaigninput

int main(int argc,char** argv) { return campaignmenu::Run<campaigninput::Native>(argc,argv); }