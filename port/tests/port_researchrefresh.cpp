#include "research_panel_native.h"
#include "../src/moho/ResearchRefresh.h"
#include "researchrefresh_fixture.h"
#include <algorithm>

namespace researchrefresh {
using Moho::ui::Element;
using Moho::ui::Scene;
using Moho::ui::Kind;
using Moho::ui::ResearchRefresh;
struct Client : researchpanel::Native {
    Element buttons[3],icons[3],lines[3];
    Scene tree;
    std::vector<Moho::ResearchPanel::Node> nodes;
    Moho::ResearchPanel::GridData grid;
    explicit Client(const Plan& p):Native(p) {
        Run(prerequisites[p.index%5]);
        panel.Load();
        nodes=panel.Nodes("UEF_LAND");
        // This fixture publishes the controls in alpha, beta, choice order.
        std::sort(nodes.begin(),nodes.end(),[](auto& a,auto& b){return a.id<b.id;});
        grid=panel.Grid();
        grid.lineActive=active;
        grid.lineInactive=inactive;
        grid.colors["unresearched"]="11223344";
        grid.colors["unavailable"]="55667788";
        for (unsigned k=0;k<3;++k) {
            buttons[k].kind=Kind::Button;
            buttons[k].name=names[k];
            icons[k].name="icon_"+std::string(names[k]);
            icons[k].style.color=0;
            lines[k].name=wires[k];
            tree.AddLayer(buttons[k]);
            if ((p.index+k)%7) tree.AddLayer(icons[k]);
            if ((p.index+k)%11) tree.AddLayer(lines[k]);
        }
    }
    void Update(bool open) {
        ResearchRefresh update{nodes,grid};
        update.lookup=[this](auto& name){return tree.Find(name.c_str());};
        update.image=[](Element& e){Paint(e.name.c_str(),e.style.textures[0].c_str());};
        update.button=[](Element& e) {
            auto& t=e.style.textures;
            std::printf("button:%s=%s/%s/%s/%s ",e.name.c_str(),t[0].c_str(),t[2].c_str(),
                        t[1].c_str(),t[3].c_str());
        };
        update.refresh=[](Element& e){Refresh(e.name.c_str());};
        update.Lines();
        update.Prices(open);
        for (auto& e:icons) Show(e.style.color);
    }
};
}
int main(int argc,char** argv) { return researchrefresh::Execute<researchrefresh::Client>(argc,argv); }
