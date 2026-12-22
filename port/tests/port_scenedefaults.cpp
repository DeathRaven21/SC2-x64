#include "scenedefaults_fixture.h"
#include "UISceneDefaults.h"

namespace scenedefaults {
using namespace Moho::ui;
struct Native {
    static void Test(Trial t) {
        std::string key=t.Key();
        auto e=t.Kind()==0?NewLabel(key):t.Kind()==1?NewImage(key):NewButton(key);
        key.clear();
        Check(e.enabled==(t.Kind()==2) && e.name==t.Key());
        Check(!e.secondary && !e.skipHit && e.tooltip.empty() && e.events.empty() && e.children.empty());
        Check(!e.style.shadow && !e.style.wrap && !e.style.horizontal && !e.style.vertical && !e.style.image.tiled);
        Check(e.style.font.empty() && e.style.text.empty());
        for (auto& path:e.style.textures) Check(path.empty());
        Check(e.style.uv.x0==0 && e.style.uv.y0==0 && e.style.uv.x1==1 && e.style.uv.y1==1);
        e.secondary=t.Secondary();
        Scene s;
        s.AddLayer(e);
        Check(s.Find(t.Key())==&e && s.Pick(0,0,true)==&e);
        Check(bool(s.Pick(0,0,false))!=t.Secondary());
        Fields(e.visible,e.skipHit,e.secondary,e.id,e.order,e.selectionIndex,
               e.style.color,e.style.opacity,e.style.localize,e.name.c_str());
    }
};
} // namespace scenedefaults
int main(int argc,char** argv) { return scenedefaults::Run<scenedefaults::Native>(argc,argv); }
