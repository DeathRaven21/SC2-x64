#include "customaistate_fixture.h"
#include "campaignmenu_native.h"
#include "../src/moho/CustomAIMenu.h"

namespace customaistate {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    Case trial;
    Host host;
    ui::Scene panel;
    ui::Element* nodes[10]{};
    AIOption<OptionSelection> option;
    Menu menu{host};
    static void Setup() {}
    explicit Native(Case t) : trial(t) {
        host.load=[&](const char* alias,const char* name) {
            Load(alias,name);
            return &panel;
        };
        host.transitions.hide=[](ui::Scene& scene) {
            Check(!scene.visible && scene.active);
            std::printf(" hide");
        };
        std::vector<std::string> labels;
        for (U j=0;j<10;++j) if (t.Have(j)) labels.push_back(names[j]);
        campaignmenu::Panel(panel,labels);
        for (U j=0;j<10;++j) nodes[j]=panel.Find(names[j]);
        panel.visible=t.Visible();panel.active=t.Active();
        nodes[0]->rect.x0=t.X();nodes[0]->rect.y0=t.Y();
        nodes[1]->order=-777;
        nodes[3]->visible=(t.i&4)!=0;
        if (nodes[8]) nodes[3]->AddChild(nodes[8]);
        if (nodes[8] && nodes[9]) nodes[8]->AddChild(nodes[9]);
    }
    void Trace() {
        State(menu.initialized,menu.open,menu.difficulty,menu.width,menu.height,menu.x,menu.y);
        Check(menu.options.empty() && menu.categories.empty() && menu.settings.empty());
        Check(menu.index.elements.empty() && menu.index.requests.empty() && !menu.selection);
    }
    void Initialize() {
        menu.selection=nodes[1];
        menu.open=true;
        menu.Initialize();
    }
    void Dump() {
        Check(menu.scene==&panel);
        ui::Element* found[]{menu.group,menu.blocker,menu.background,menu.dropdown,
                            menu.scrollbar,menu.up,menu.down,menu.downEnd};
        U mask=0;
        for (U j=0;j<8;++j) {
            Check(found[j]==nodes[j]);
            if (found[j]) mask|=1u<<j;
        }
        Controls(panel.visible,panel.active,nodes[1]->order,nodes[3]->visible,nodes[8] && nodes[8]->visible,
                 nodes[9] && nodes[9]->visible,mask);
    }
    void Populate() {
        if (!(trial.i%3)) return;
        menu.settings.emplace("difficulty",Item(trial.i));
        menu.index.ByElement(nodes[1])=&option;
        menu.index.ByRequest(names[2])=&option;
        AddOption(menu.options,&option);
        OptionCategory group;
        group.name=names[2];
        AddOption(group.options,&option);
        AddCategory(menu.categories,group);
    }
};
} // namespace customaistate

int main(int argc,char** argv) { return customaistate::Run<customaistate::Native>(argc,argv); }