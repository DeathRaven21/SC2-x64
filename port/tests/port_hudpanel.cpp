#include "userlist_native.h"
#include "hudpanel_fixture.h"
#include "../src/moho/HudCommandPanel.h"

namespace userlist {
struct PanelProbe : Native {
    Moho::ui::Scene scene;
    Moho::ui::Element list,label,group,world;
    Moho::ui::HudCommandPanel panel;
    bool input=false,abilities=false;
    PanelProbe() {
        list.name="l_abils";
        label.name="label_abil_name";
        group.name="g_firemode";
        scene.AddLayer(list);
        scene.AddLayer(label);
        scene.AddLayer(group);
        panel.worldFocus=&world;
        panel.focus=[this](auto* e) { Check(e==&list || e==&world);Trace(e==&list?'l':'w'); };
        panel.transitions.hide=[](auto&) { Trace('-'); };
        panel.transitions.show=[](auto&) { Trace('+'); };
        panel.input=[this](bool value) { Trace('i');input=value; };
        panel.world=[](bool show) { Trace(show?'W':'H'); };
        panel.controllerSlots=[](const auto& s,bool tick) { Slots('C',U(s.size()),tick); };
        panel.common=[](const auto& s,bool tick) { Slots('P',U(s.size()),tick); };
        panel.abilities=[](const auto& s,bool tick) { Slots('A',U(s.size()),tick); };
        panel.hasAbilities=[this] { return abilities; };
        panel.setup=[](const auto& s) { Slots('S',U(s.size()),false); };
    }
    void Test(U i) {
        PanelTrial t{i};
        view.selected.clear();
        for (U j=0;j<t.Count();++j) view.selected.try_emplace(12+j,&units[j]);
        panel.scene=t.Missing()?nullptr:&scene;
        scene.visible=t.Bit(0);
        scene.active=t.Bit(1);
        label.visible=group.visible=true;
        panel.requested=t.Bit(2);
        panel.controller=t.Bit(3);
        panel.hidden=t.Bit(4);
        panel.retainFocus=t.Bit(5);
        panel.retainMenu=t.Bit(6);
        abilities=t.Bit(7);
        input=t.Bit(8);
        switch (t.Mode()) {
        case 0: case 1: panel.Show(view,t.Mode());break;
        case 2: panel.Tick(view);break;
        case 3: panel.Selection(view,orders.Selected());break;
        }
        Result(panel.requested,scene.visible,input,label.visible,group.visible);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::PanelProbe>(argc,argv); }
