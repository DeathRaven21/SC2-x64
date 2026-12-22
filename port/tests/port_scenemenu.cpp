#include "../src/moho/UISceneMenu.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenemenu_fixture.h"

namespace scenemenu {
using namespace Moho::ui;
struct Native {
    Scene scene;
    Element* menu;
    std::optional<SceneMenu> layout;
    Native(File& file,Case c) {
        Check(scene.Load(file) && scene.Layers().size()==c.Count());
        menu=scene.Layers().back();
        layout=SceneMenu::Find(file,*menu);
        Check(layout.has_value() && menu->skipHit);
        Check(layout->mode==0 || c.i%5==1);
        if (c.Rows()) Check(!SceneMenu::Find(file,*scene.Layers()[0]));
    }
    void Expand(U id) { layout->Expand(*menu,scene.Find(id)); }
    void Collapse() { layout->Collapse(*menu); }
    void Dump() {
        for (auto* e:scene.Layers())
            State(e->rect.x0,e->rect.y0,e->rect.x1,e->rect.y1,e->visible);
    }
};
} // namespace scenemenu
int main(int argc,char** argv) { return scenemenu::Run<scenemenu::Native>(argc,argv); }