#include "mauitextures_native.h"
#include "mauiscroll_fixture.h"
#include "../src/moho/MauiScrollbar.h"
#include "../src/moho/GlyphRenderer.h"
#include "../src/moho/PrimitiveBatch.h"

namespace mauitest {
using namespace Moho;
struct Recorder final : PrimitiveBatch,IGlyphRenderer {
    void Submit() override { std::abort(); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& t) override {
        if (auto* file=dynamic_cast<CD3DFileBatchTexture*>(t.get())) std::printf(" %s",file->Name().c_str());
        else std::printf(" #%08x",dynamic_cast<CD3DSolidBatchTexture&>(*t).Color());
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        for (auto* v:{&a,&b,&c,&d})
            Vertex(v->position.x,v->position.y,v->position.z,v->color,v->texCoord.u,v->texCoord.v);
    }
};
struct Native : maui64::TextureState {
    Native() { MAUI_RegisterScrollbarMethods(vm.Get(),&cache); }
    CMauiScrollbar& Bar() { return dynamic_cast<CMauiScrollbar&>(*root->mChildren.front()); }
    void Draw(U n) {
        auto& c=Bar();
        Check(c.GetDerivedObjectRef().mObj==&c);
        Check(!std::strcmp(c.GetClass()->GetName(),"CMauiScrollbar"));
        Check(unsigned(c.mAxis)==(n&1));
        c.mColor=0x7f908000u+n;
        Recorder recorder;
        c.Draw(recorder,1);
        std::printf(" |");
    }
    void Event(int type,int key,float x,float y,int wheel) {
        auto& c=Bar();
        MauiEvent event;
        event.type=EMauiEventType(type);event.keyCode=key;
        event.x=x;event.y=y;event.wheelRotation=wheel;
        bool handled=c.HandleEvent(event);
        bool drag=MAUI_GetDragger()==static_cast<IMauiDragger*>(&c);
        std::printf(" E%d%d",handled,drag);
        if (drag) {
            std::printf(" %08x/%08x",Bits(c.mDragStart),Bits(c.mDragTop));
            event.x+=9.25f;
            event.y-=8.75f;
            c.OnMove(event);
            c.OnRelease(event);
            Check(MAUI_GetDragger()==static_cast<IMauiDragger*>(&c));
            MAUI_SetDragger(nullptr,nullptr,nullptr);
        }
    }
    void Direct(U n) {
        auto& c=Bar();
        Check(c.Scrollable()==root);
        c.SetScrollable(nullptr);
        Check(!c.Scrollable());
        MauiScrollValues range{-2.5f,17.5f,float(n),float(n+2)};
        auto a=CMauiScrollbar::Project(3.5f,-1.75f,range);
        std::printf(" %08x/%08x",Bits(a[0]),Bits(a[1]));
    }
    void TearDown() {
        auto p=owner.Release(Bar());
        p.reset();
        Check(root->mChildren.empty());
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
