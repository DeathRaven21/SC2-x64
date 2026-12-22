#include "../src/moho/HudCommandCost.h"
#include "../src/moho/UIScene.h"
#include "commandcost_fixture.h"

namespace commandcost {
struct Player {
    Moho::ui::Scene panel;
    Moho::ui::Element e[7];
    Player() {
        for (int i=0;i<7;++i) {
            e[i].name=names[i];
            e[i].style.color=0xf0u+i;
            e[i].style.text=std::to_string(i);
            panel.AddLayer(e[i]);
        }
    }
    void Update(const Frame& f) {
        panel.visible=f.gate!=2;
        e[0].visible=f.gate!=5;
        e[1].style.text=f.mass;
        e[2].style.text=f.energy;
        Moho::ui::HudCommandCost view;
        view.nuke=f.flags&1;
        view.antiNuke=f.flags&2;
        view.emp=f.flags&4;
        view.redirect=f.flags&8;
        view.offensive={f.counts[0],f.counts[1]};
        view.defensive={f.counts[2],f.counts[3]};
        Moho::SEconValue balance{f.availableEnergy,f.availableMass,0};
        const bool valid=f.gate!=3 && f.gate!=6 && f.gate!=7;
        view.Update(f.gate==1?nullptr:&panel,f.gate==4,valid?&balance:nullptr,Shortage);
    }
    U Color(int i) const { return e[i].style.color; }
    bool Visible(int i) const { return e[i].visible; }
    const std::string& Text(int i) const { return e[i].style.text; }
};
} // namespace commandcost
int main(int argc,char** argv) {
    return commandcost::Run<commandcost::Player>(argc>1?std::atoi(argv[1]):4096);
}
