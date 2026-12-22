#include "customaiheading_fixture.h"
#include "../src/moho/CustomAIMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace customaiheading {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    ScriptState vm;
    Host host;
    ui::Scene scene;
    ui::Element parent;
    Menu menu{host};
    Native() {
        host.lua=vm.Get();menu.scene=&scene;
        Check(!vm.Run(setup,"@heading"));
    }
    void Test(Case t) {
        menu.width=t.Width();
        auto* entry=menu.AddHeading(t.Title(),t.Parent()?&parent:nullptr,t.Left(),t.Top());
        auto* label=entry->label;
        Check(scene.Layers().size()==1 && scene.Layers().front()==label);
        Check(parent.children.size()==t.Parent() && (!t.Parent() || parent.children[0]==label));
        auto r=label->rect;
        Trace(entry->x,entry->y,label->name,label->style.text,label->style.font,r.x0,r.y0,r.x1,r.y1,
              label->order,label->skipHit,label->style.color,label->parent==&parent);
        menu.RemoveHeading(entry);
        Check(scene.Layers().empty() && parent.children.empty() && menu.headings.empty());
        Check(!lua_gettop(host.lua));
    }
};
} // namespace customaiheading

int main(int argc,char** argv) { return customaiheading::Run<customaiheading::Native>(argc,argv); }