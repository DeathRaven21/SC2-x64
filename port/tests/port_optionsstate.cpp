#include "optionsstate_fixture.h"
#include "../src/moho/OptionsMenu.h"

namespace optionsstate {
using namespace Moho;
struct Native {
    ui::Scene panels[SceneCount];
    ui::Element items[Count];
    OptionsMenuHost host;
    OptionsMenu menu{host};
    bool nav=false,changed=false;
    void Start() {
        for (U j=0;j<SceneCount;++j) {
            panels[j].visible=trial.Flag(j);
            panels[j].active=trial.Flag(j+6);
        }
        for (U j=0;j<Count;++j) {
            items[j].name=names[j];
            if (trial.Flag(12+j)) panels[trial.Page()].AddLayer(items[j]);
        }
        host.controller=trial.Flag(19);
        host.adapterRestricted=trial.Flag(20);
        host.focus=[](ui::Element* target) { Focused(target!=nullptr); };
        host.mainMenu=[](bool show) { mainmenu::Service("main",show); };
        host.displayValues=Display;
        host.displayBindings=Bindings;
        host.bindingsBlocked=trial.Flag(25);
        host.frontendActive=trial.Flag(26);
        host.mainActive=trial.Flag(27);
        host.saveValues=Saved;
        host.navigation=&nav;
        host.navigationChanged=&changed;
        menu.initialized=true;
        menu.active=trial.Flag(21);
        menu.menu=&panels[Home];
        menu.audioVideo=&panels[AV];
        menu.controls=&panels[Controls];
        menu.interfacePage=&panels[Interface];
        menu.advanced=trial.Flag(22)?&panels[Advanced]:nullptr;
        menu.layout=&panels[Layout];
        menu.keyCount=trial.Lines();
    }
    void Fields() {
        OptionsMenu::KeyRow row;
        OptionsMenu::Choice choice;
        Check(!row.group && !row.binding && !row.action);
        Check(choice.text.empty() && choice.key.empty() && choice.number==0 && !choice.flag);
        menu.dropdown=trial.Flag(23)?&items[Group]:nullptr;
        menu.list=trial.Flag(24)?&items[List]:nullptr;
        menu.keyOffset=trial.Offset();
        Metadata(host.adapterRestricted,menu.menu,menu.advanced,menu.dropdown,menu.list,menu.keyOffset,menu.keyCount);
    }
    void Page() {
        if (trial.Page()==AV) menu.SelectPage(menu.audioVideo);
        if (trial.Page()==Controls) menu.SelectPage(menu.controls);
        if (trial.Page()==Interface) menu.SelectPage(menu.interfacePage);
    }
    void Read() {
        for (U j=0;j<3;++j) {
            auto& v=menu.values.emplace_back();
            v.bar=&items[j==1?Other:Bar];
            v.number=-100;
            v.minimum=trial.Minimum(j);
            v.maximum=trial.Maximum(j);
            U raw=trial.Fraction();
            std::memcpy(&v.bar->style.fill,&raw,sizeof raw);
        }
        menu.ReadSlider(trial.Key());
        for (const auto& v:menu.values) Sample(v.number);
    }
    void BindingsPage() { menu.ShowBindings(); }
    void Close(bool save) { menu.Close(save); }
    void Dump() {
        U visible=0;
        for (U j=0;j<SceneCount;++j) if (panels[j].visible) visible|=1u<<j;
        State(menu.active,menu.page?int(menu.page-panels):-1,menu.selected==&items[Selection],
              menu.BindingsVisible(),visible,nav,changed);
    }
};
} // namespace optionsstate
int main(int argc,char** argv) { return optionsstate::Run<optionsstate::Native>(argc,argv); }
