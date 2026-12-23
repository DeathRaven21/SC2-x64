#include "research_panel_native.h"
#include "../src/moho/ResearchRollover.h"
#include "researchrollover_fixture.h"

namespace researchrollover {
using namespace Moho;
using namespace Moho::ui;
struct Fixture : researchpanel::Native {
    Scene tree,tip;
    Element widgets[count];
    ResearchHover hover;
    ResearchTooltip tips{ui.Get()};
    LuaObject definitions;
    ResearchRollover rollover{orders,panel,tips,hover,definitions};
    explicit Fixture(const Plan& p):Native(p) {
        Run(script);
        Run(("details("+std::to_string(p.index)+")").c_str());
        panel.Load();
        definitions=ResearchPanel::ReadScript(ui.Get(),"/lua/sim/Research.lua","ResearchDefinitions");
        tree.visible=tree.active=true;
        tip.visible=p.Visible();
        tip.active=p.Active();
        for (U j=0;j<count;++j) {
            auto& e=widgets[j];
            e.name=controls[j];
            e.visible=j!=4 && j!=5;
            (j<background?tree:tip).AddLayer(e);
            int x=j==background?7:p.Left()+int(j)*117;
            int y=j==background?15:p.Top()+int(j)*41;
            e.rect={x,y,x+(j==background?113:p.Width()),y+(j==background?71:p.Height())};
        }
        hover.tree=&tree;
        hover.tip=&tip;
        hover.current=widgets;
        hover.controller=p.Pad();
        hover.transitions.show=[this](Scene& s){Check(&s==&tip);Shown();};
        rollover.caption=Local;
        rollover.setText=[](Element& e,const std::string& text) {
            e.style.text=text;
            Label(e.name.c_str(),text);
        };
    }
    void Enter(unsigned index) {
        rollover.Show(widgets[index]);
        Check(!lua_gettop(ui.Get()) && !hover.current);
        U flags=0;
        for (U k=0;k<count;++k) flags|=U(widgets[k].visible)<<k;
        auto bg=widgets[background].rect;
        State(tip.visible,flags,bg.x0,bg.y0,bg.x1,bg.y1);
    }
    void LoseFocus() { view.army=~0u; }
};
}
int main(int argc,char** argv) {
    return researchrollover::Run<researchrollover::Fixture>(argc,argv);
}
