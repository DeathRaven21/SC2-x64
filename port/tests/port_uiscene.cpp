#include "../src/moho/UIScene.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"

namespace uiscene {
using namespace Moho::ui;
struct Native {
    static constexpr bool useCompressed=true;
    Scene scene;
    static int Id(const Control* p) { return p?int(static_cast<const Element*>(p)->id):-1; }
    static gpg::Rect2i Rect(const View* v) {
        return v?gpg::Rect2i{v->x,v->y,v->x+v->w,v->y+v->h}:gpg::Rect2i{};
    }
    bool Load(File& f,Bytes*,int w,int h,const View* view) {
        auto r=Rect(view);
        if (!scene.Load(f,w,h,view?&r:nullptr)) return false;
        for (auto* e:scene.Layers()) if (e->userData!=0) return false;
        f.Unload(); // all strings, event chains and control links must outlive the BDF
        return true;
    }
    void Arrange(int w,int h,const View* view) {
        auto r=Rect(view);
        scene.Arrange(w,h,view?&r:nullptr);
    }
    unsigned Size() const { return unsigned(scene.Layers().size()); }
    int Pick(int x,int y,bool mode) { return Id(scene.Pick(x,y,mode)); }
    int Find(U id) { return Id(scene.Find(id)); }
    void Draw(bool visible) {
        scene.visible=visible;
        scene.Draw([](Element& e) {std::printf(" %u",e.id);});
    }
    Node Describe(unsigned i) {
        auto& e=*scene.Layers()[i];
        Node a;
        a.id=e.id; a.order=e.order; a.name=e.name;
        a.selectionIndex=e.selectionIndex;
        a.radioAxis=e.style.radioAxis;
        a.radioSelection=e.radioSelection;
        a.radioAnimate=e.style.radioAnimate;
        a.mUnknown18=e.mUnknown18;a.mUnknown1C=e.mUnknown1C;
        a.l=e.rect.x0; a.r=e.rect.x1; a.t=e.rect.y0; a.b=e.rect.y1;
        std::memcpy(&a.rotation,&e.rotation,4);
        a.visible=e.visible; a.skip=e.skipHit; a.secondary=e.secondary;
        a.parent=Id(e.parent);
        for (auto* p:e.children) a.children.push_back(Id(p));
        for (auto& [id,actions]:e.events)
            for (auto& cmd:actions) a.events[id].emplace_back(cmd.name,cmd.argument);
        return a;
    }
};
} // namespace uiscene

int main(int argc,char** argv) {
    return uiscene::Run<uiscene::Native>(argc,argv);
}
