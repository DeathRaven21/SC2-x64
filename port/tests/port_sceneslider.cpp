#include "shape_batch.h"
#include "UISceneSlider.h"
#include "MauiEvent.h"
#include "D3DResources.h"
#include "UISceneTextures.h"
#include "UISceneStack.h"
#include "UISceneConsole.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "sceneslider_fixture.h"

namespace sceneslider {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { return {config.ThumbWidth(),config.ThumbHeight(),0}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
};
struct Batch : shapes::Session {
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) { sceneslider::Draw(static_cast<Sheet&>(*value).id); }
};
struct Native : ID3DDeviceResources {
    SceneTextures queue;
    SceneSlider* slider=nullptr;
    Element other;
    uiscene::Memory io;
    SceneStackHost host{io};
    SceneStack stack{host};
    Element* element=nullptr;
    std::weak_ptr<Sheet> retained[64];
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && !fallback);
        if (!Load(name)) return {};
        Check(serial<64);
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
        Check(element && element->kind==Kind::Slider);
        slider=&element->style.widget.Slider();
        stack.Update(config.Elapsed());
    }
    ~Native() {
        auto copy=*element;
        Check(copy.style.widget.GetSlider()!=slider);
        copy.style.widget.Slider().index=1776;
        Check(slider->index!=1776);
        copy.style.widget={};
        queue.Release();
        stack.Clear();
        Check(!host.capture || host.capture==&other);
        for (auto& reference:retained) Check(reference.expired());
    }
    void SetState(int state) { slider->SetState(*element,state,this); }
    bool Event(U type,U key,float x,float y) {
        MauiEvent event;
        event.type=EMauiEventType(type);event.keyCode=key;
        event.x=x;event.y=y;
        return slider->Handle(*element,event,host.capture,this);
    }
    static U Id(const std::shared_ptr<ID3DTextureSheet>& sheet) {
        return sheet?static_cast<const Sheet&>(*sheet).id:0;
    }
    void Report() {
        State(Id(slider->track),Id(slider->thumb),Bits(element->style.opacity),element->style.color,
              slider->step,slider->axis,slider->index,slider->state,slider->pressed,
              host.capture==element?1:host.capture?2:0);
    }
    Box Measure() {
        auto r=slider->HandleRect(*element);
        Box bounds{r.x0,r.x1,r.y0,r.y1};
        Limit(bounds,slider->Maximum(*element));
        return bounds;
    }
    void Render() {
        Batch batch;
        slider->Draw(batch,*element);
        batch.Flush();
    }
};
void Boundaries() {
    Element item;
    item.kind=Kind::Slider;
    auto& widget=item.style.widget.Slider();
    widget.axis=1;
    auto bounds=widget.HandleRect(item);
    Check(!bounds.x0 && !bounds.y0 && !bounds.x1 && !bounds.y1);
    Check(!widget.Maximum(item));
    item.rect={0,0,30,15};
    widget.step=0;
    widget.thumb=std::make_shared<Sheet>();
    Check(!widget.Maximum(item));
    widget.pressed=true;
    MauiEvent event;
    event.type=MET_MouseMotion;
    Element* capture=nullptr;
    widget.Handle(item,event,capture,nullptr);
    Check(!widget.index && capture==&item);
}
} // namespace sceneslider
int main(int argc,char** argv) {
    sceneslider::Boundaries();
    return sceneslider::Run<sceneslider::Native>(argc,argv);
}