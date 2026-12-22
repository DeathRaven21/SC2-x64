#include "customairelease_fixture.h"
#include "../src/moho/CustomAIMenu.h"

namespace customairelease {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    Host host;
    ui::Scene scene;
    ui::Element parent;
    Menu menu{host};
    AIOption<OptionRanges> a;
    AIOption<OptionSelection> b;
    AIOption<float> c;
    AIOption<std::string> d;
    AIOptionBase* items[4]{&a,&b,&c,&d};
    static void Setup() {}
    Native() { menu.scene=&scene; }
    ~Native() {
        Check(scene.Layers().empty() && parent.children.empty() && menu.rows.empty());
        Check(!a.controls && !b.controls && !c.controls && !d.controls);
    }
    void Add(U kind) {
        auto row=std::make_unique<OptionControls>();
        for (U j=0;j<count[kind];++j) {
            auto* node=row->layers.Make(ui::Kind::Label,"control");
            node->id=kind*16+j;
            node->order=int(node->id);
            node->SetParent(j?row->layers.nodes.front().get():&parent);
        }
        row->layers.Attach(scene);
        items[kind]->type=ECustomAIType(kind);
        if (!kind) a.controls=row.get();
        if (kind==1) b.controls=row.get();
        if (kind==2) c.controls=row.get();
        if (kind==3) d.controls=row.get();
        menu.rows.push_back(std::move(row));
    }
    void Release(const std::vector<U>& ids) {
        OptionList options;
        for (U id:ids) AddOption(options,items[id]);
        menu.RemoveControls(options);
    }
    void TraceLayers() {
        std::printf(" [%u]",U(menu.rows.size()));
        for (auto* layer:scene.Layers()) Trace(layer->id);
    }
};
} // namespace customairelease

int main(int argc,char** argv) { return customairelease::Run<customairelease::Native>(argc,argv); }