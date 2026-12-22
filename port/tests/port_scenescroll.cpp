#include "UISceneScrollBarDraw.h"
#include "UISceneTextures.h"
#include "UISceneConsole.h"
#include "MauiEvent.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenescroll_fixture.h"

namespace scenescroll {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { return {13,config.Cap(id),0}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
};
static U Id(const std::shared_ptr<ID3DTextureSheet>& value) {
    return value?static_cast<const Sheet&>(*value).id:0;
}
struct Batch {
    U texture=0;
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) {
        texture=Id(value);
        Draw(texture);
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) {
        editdraw::Quad(texture,&a,&b,&c,&d);
    }
};
struct Native : ID3DDeviceResources {
    uiscene::Memory io;
    SceneStackHost host{io};
    SceneStack stack{host};
    SceneTextures queue;
    Element* element=nullptr;
    Element other;
    SceneScrollBar* bar=nullptr;
    std::weak_ptr<Sheet> retained[96];
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && !fallback);
        if (!Load(name)) return {};
        Check(serial<96);
        auto sheet=std::make_shared<Sheet>();
        retained[serial]=sheet;
        return sheet;
    }
    Native() {
        io.data=config.Make();
        host.device=this;
        host.textures=&queue;
        host.width=1280;host.height=720;
        host.capture=config.OtherCapture()?&other:nullptr;
        queue.collecting=config.Queued();
        auto* scene=stack.Load("alias","ui");
        Check(scene);
        element=scene->Find(9u);
        Check(element && element->kind==Kind::Scroll);
        bar=&element->style.widget.Scroll();
        Check(bar->target==scene->Find(42u));
        bar->custom=config.Custom();
        bar->bounds=config.Limits();
        bar->axis=config.Axis();
        bar->customLines=[](int axis,float v) { Move('L',axis,v); };
        if (config.Page()) bar->customPages=[](int axis,float v) { Move('P',axis,v); };
        bar->customPosition=[](int axis,float v) { Move('A',axis,v); };
        if (bar->target) {
            bar->query=Query;
            bar->lines=[](int axis,float v) { Move('l',axis,v); };
            bar->pages=[](int axis,float v) { Move('p',axis,v); };
            bar->position=[](int axis,float v) { Move('a',axis,v); };
        }
        stack.Update(config.Elapsed());
        if (bar->bounds[0]<bar->bounds[1]) {
            auto span=bar->Measure(element->rect,bar->bounds);
            std::printf(" scale %08x.%08x",Bits(span.first),Bits(span.last));
        }
    }
    ~Native() {
        {
            auto copy=*element;
            auto& data=copy.style.widget.Scroll();
            Check(!data.target && !data.query && !data.dragging);
            data.first=17.625f;
            Check(data.first!=bar->first);
        }
        queue.Release();
        stack.Clear();
        Check(!host.capture || host.capture==&other);
        for (auto& reference:retained) Check(reference.expired());
    }
    void Finish() {
        queue.Finalize(this,[this](Element& item) { Check(&item==element);Refresh(); });
    }
    void Refresh() { bar->Refresh(*element,this,&queue); }
    void SetState(int state) { bar->SetState(*element,state,this,&queue); }
    bool Event(U type,U key,float x,float y,int wheel) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.keyCode=key;event.x=x;event.y=y;event.wheelRotation=wheel;
        return bar->Handle(*element,event,host.capture,this,&queue);
    }
    void Report() {
        State(Id(bar->track),Id(bar->start),Id(bar->end),Id(bar->middle),
              Bits(element->style.opacity),element->style.color,U(queue.Names().size()),U(queue.WidgetCount()),
              !!bar->target,bar->state,Bits(bar->anchor),Bits(bar->first),bar->dragging,
              host.capture==element?1:host.capture?2:0);
    }
    void Render() {
        Batch batch;
        DrawScrollBar(batch,*element,*bar);
    }
};
} // namespace scenescroll
int main(int argc,char** argv) { return scenescroll::Run<scenescroll::Native>(argc,argv); }