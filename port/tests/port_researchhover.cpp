#include "researchhover_fixture.h"
#include "../src/moho/ResearchHover.h"
namespace researchhover {
using namespace Moho::ui;
struct Native {
    Element controls[10];
    Scene tree,tip;
    ResearchHover hud;
    explicit Native(int i) {
        hud.controller=i&1;
        hud.tree=&tree;
        if (!(i&16)) hud.tip=&tip;
        else hud.controller=true;
        tip.visible=i&2;
        tip.active=i&4;
        for (unsigned k=0;k<10;++k) {
            auto& e=controls[k];
            e.name=names[k];
            e.userData=k;
            e.visible=(unsigned(i)*1664525u+1013904223u)>>k&1;
            tree.AddLayer(e);
            if (k<8) hud.controls.push_back(&e);
        }
        controls[3].AddChild(&controls[8]);
        controls[8].AddChild(&controls[9]);
        hud.focus=[](Element* e){Focused(e->userData);};
        hud.transitions.hide=[](Scene&){Hidden();};
        if (i&32) hud.current=controls;
    }
    void State() {
        unsigned mask=0;
        for (auto& e:controls) mask=2*mask+unsigned(e.visible);
        std::printf("%d%d%d:%d:%x ",hud.Panel()!=nullptr,hud.Tooltip()!=nullptr,
                    tip.visible,hud.current?hud.current->userData:-1,mask);
    }
    void Select(int k) { hud.Select(controls[k]); }
    void Clear(int k) { hud.Clear(k<3?controls+k:nullptr); }
    bool Hide(bool dispatch) {
        if (dispatch) return hud.HideTooltip();
        hud.Hide();
        return true;
    }
};
}
int main(int argc,char** argv) { return researchhover::Run<researchhover::Native>(argc,argv); }
