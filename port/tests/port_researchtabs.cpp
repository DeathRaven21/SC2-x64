#include "../src/moho/ResearchTabs.h"
#include "researchtabs_fixture.h"

namespace researchtabs {
using namespace Moho;
struct Native {
    ui::ResearchTabs tabs;
    ui::Element choices[count],group,image,label;
    ui::Scene layer;
    std::string forced="DIRECT_PANEL_JUMP";
    explicit Native(int i) {
        group.name="rg_unit_type";
        group.kind=ui::Kind::RadioGroup;
        layer.AddLayer(group);
        label.name="label_unit_type";
        if (!(i&4)) layer.AddLayer(label);
        for (unsigned k=0;k<count;++k) {
            auto& item=choices[k];
            item.name=options[k];
            item.kind=ui::Kind::Toggle;
            item.selectionIndex=int(k);
            item.userData=int(k);
            item.SetParent(&group);
        }
        group.radioSelection=i%3-1;
        tabs.faction=(i&8)?"EXTENDED_USER_FACTION":"UEF";
        tabs.category="LAND";
        tabs.tree=&layer;
        tabs.controller=i&1;
        if (!(i&2)) tabs.background=&image;
        tabs.radio.dispatch=[](ui::Element& e,const MauiEvent& event) {
            Send(e.userData,int(event.type));
            return true;
        };
        tabs.refreshImage=[](ui::Element& e){Texture(e.style.textures[0].c_str());};
        tabs.rebuild=[&]{Rebuild(tabs.Category());};
        tabs.refreshTooltip=Tip;
    }
    void Select(const char* tab) { tabs.Select(tab); }
    void Command(const char* tab) { std::printf("cmd%d ",tabs.SetResearchUnitType(tab)); }
    void State(bool force) {
        U mask=0;
        for (auto& c:choices) mask=mask*2+c.checked;
        Dump(tabs.Faction(),tabs.Category(),tabs.Layout(force?&forced:nullptr),
             label.style.text.c_str(),group.radioSelection,mask);
    }
};
}
int main(int argc,char** argv) { return researchtabs::Run<researchtabs::Native>(argc,argv); }
