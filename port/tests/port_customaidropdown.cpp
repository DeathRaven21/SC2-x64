#include "customaidropdown_fixture.h"
#include "../src/moho/CustomAIMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace customaidropdown {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    struct Runtime {
        ScriptState vm;
        Runtime() { Check(!vm.Run("function import(path) return {} end","@setup")); }
    };
    Host host;
    Menu menu{host};
    ui::ListBox::Font font;
    ui::Scene scene;
    ui::Element nodes[12]{},label[2]{};
    AIOption<OptionSelection> items[2];
    AIOption<OptionRanges> other;
    AIOptionBase helper;
    OptionControls controls[2];
    Native(Case t,Runtime& runtime) {
        host.lua=runtime.vm.Get();
        host.clearHighlight=[&](ui::Element& node){ Highlight(node.id); };
        font={t.Height(),t.Leading(),listbox::Width};
        for (U j=0;j<12;++j) {
            nodes[j].id=nodes[j].order=int(j);
            scene.AddLayer(nodes[j]);
        }
        menu.scene=&scene;
        menu.background=nodes;menu.dropdown=nodes+1;menu.scrollbar=nodes+2;
        menu.up=nodes+3;menu.down=nodes+4;menu.downEnd=nodes+5;
        menu.list.element=menu.dropdown;menu.list.font=&font;
        menu.dropdown->visible=false;
        for (U j=0;j<2;++j) {
            auto& item=items[j];auto& group=controls[j];
            item.type=ECAIT_Selection;item.preset=true;
            item.controls=&group;
            if (t.Difficulty(j)) item.reloadRequest="difficulty";
            group.value=label+j;group.track=nodes+8+j;group.button=nodes+6+j;
            group.highlighted=t.Highlight(j);
            int x=t.X(j),y=t.Y(j);
            group.track->rect={x,y,x+165,y+28};
            group.track->rotation=t.Rotation(j);
            menu.index.ByElement(group.button)=&item;
            for (U k=0;k<t.Count(j);++k) item.value.AddName(t.Name(j,k));
        }
        menu.index.ByElement(nodes+10)=&other;
        menu.index.ByRequest("theme")=&items[1];
        helper.reloadRequest="theme";helper.changed="modified setting";
        OptionCategory row;
        row.options={&helper};
        AddCategory(menu.categories,row);
    }
    ~Native() { Check(!lua_gettop(host.lua)); }
    void Show(U id) { menu.ShowDropdown(nodes+id,false); }
    void Close() { menu.ShowDropdown(nullptr,true); }
    void Pick(int row) { menu.list.selected=row;menu.PickSelection(menu.list); }
    void Trace() {
        U visible=0;
        for (U j=0;j<6;++j) if (nodes[j].visible) visible|=1u<<j;
        State(visible,menu.selection?menu.selection->id:0,controls[0].highlighted+2*controls[1].highlighted,
              menu.list.selected,menu.list.first,menu.difficulty);
        for (U i=0;i<2;++i) {
            const auto& n=nodes[i];
            Box(n.rect.x0,n.rect.y0,n.rect.x1,n.rect.y1,n.rotation,n.order);
            Text(items[i].value.selected);Text(label[i].style.text);
        }
        for (auto* node:scene.Layers()) listbox::Index(node->id);
        for (const auto& text:menu.list.items) Text(text);
    }
};
} // namespace customaidropdown

int main(int argc,char** argv) { return customaidropdown::Run<customaidropdown::Native>(argc,argv); }