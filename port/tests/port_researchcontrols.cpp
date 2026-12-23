#include "research_panel_native.h"
#include "../src/moho/ResearchControls.h"
#include "../src/moho/ResearchTabs.h"
#include "researchcontrols_fixture.h"

namespace researchcontrols {
using namespace Moho;
using namespace Moho::ui;
static void DumpList(const LayerList& list,Element* group) {
    for (auto* e:list) {
        auto& r=e->rect;
        Dump(e->name.c_str(),r.x0,r.x1,r.y0,r.y1,e->order,unsigned(e->userData),e->parent==group,
             e->visible,e->skipHit,e->secondary,e->rotation,e->kind==Kind::Label?e->style.text:e->style.textures[0]);
        if (styled && e->order==1001) Color(e->style.color);
        if (styled && e->order==1000) Enabled(e->enabled);
        for (auto& [key,actions]:e->events) for (auto& action:actions)
            std::printf(" %d:%s=%s",key,action.name.c_str(),action.argument.c_str());
    }
}
struct Client : researchpanel::Native {
    Scene tree;
    Element frame,bg,radio,items,tooltip;
    LayerList controls,lines;
    std::vector<Element> cells,wires;
    ResearchControls build{tree,cells,wires,controls};
    ResearchTabs tabs;
    explicit Client(const Plan& p):Native(p) {
        Run(script);
        Run(p.Change().c_str());
        tree.width=p.Width();tree.height=p.Height();
        frame.name="grid_frame";tree.AddLayer(frame);
        bg.name="bg";tree.AddLayer(bg);
        radio.name="rg_unit_type";tree.AddLayer(radio);
        items.name="g_research_items";tree.AddLayer(items);
        tooltip.name="g_tooltip";tree.AddLayer(tooltip);
        frame.rect.x0=p.Left();
        frame.rect.y0=p.Top();
        build.lines=&lines;
        build.focus=[](Element* e){FocusName(e->name.c_str());};
        build.refresh=[this](Element& e,const ResearchPanel::Node& node){
            if (!styled) { std::printf(" refresh:%s",e.name.c_str());return; }
            ResearchControls::Style(cells,std::size_t(&e-cells.data())/ResearchControls::stride,node,panel.Grid());
            auto& t=e.style.textures;
            if (e.enabled) std::printf(" %s=%s/%s",e.name.c_str(),t[0].c_str(),t[2].c_str());
        };
        tabs.category="LAND";tabs.faction="UEF";
        auto read=[&](const char* path,const char* field) {
            return ResearchPanel::ReadScript(ui.Get(),path,field);
        };
        auto grid=read("/lua/ui/game/research/research_grid.lua","research_grid");
        auto script=read("/lua/sim/Research.lua","ResearchDefinitions");
        auto layout=read("/lua/ui/game/research/research_layout.lua","research_layout");
        panel.LoadLayout(script,layout,ResearchPanel::ReadGrid(grid,p.Pad()),"icon_jp");
    }
    void Build(bool open,bool forced) {
        bool dirty=true;
        const std::string layout="UEF_LAND";
        build.Build(panel,panel.Nodes(tabs.Layout(forced?&layout:nullptr)),open,dirty);
        std::printf(" %d.%u",dirty,unsigned(items.children.size()));
        for (auto* e:tree.Layers()) if (e->order>=500) {
            auto& l=e->layout;
            Check(l.middleX.offset==tree.width/2-e->rect.x0 && l.middleX.enabled==1);
            Check(l.middleY.offset==tree.height/2-e->rect.y0 && l.middleY.enabled==1);
        }
        DumpList(controls,&items);
        DumpList(lines,&items);
        if (open) {
            build.Initial(panel.Grid(),tabs.Layout(),[](Element& target){Tooltip(target.name.c_str());});
            std::printf(" shown:%d",tooltip.visible);
        }
    }
    ~Client() {
        bool dirty=true;
        build.Build(panel,{},true,dirty);
        Check(!dirty && items.children.empty() && controls.empty() && lines.empty());
        Check(tree.Layers().size()==5);
        tree.DetachLayer(&items);
        tree.DetachLayer(&items);
        Check(tree.Layers().size()==4 && items.name=="g_research_items");
        auto owned=std::make_unique<Element>();
        tree.AddLayer(*owned);
        tree.RemoveLayer(owned);
        Check(!owned && tree.Layers().size()==4);
    }
};
}
int main(int argc,char** argv) {
    using namespace researchcontrols;
    int result=Execute<Client>(argc,argv,true);
    return result|Execute<Client>(argc,argv,false);
}
