#include "UIStatusBar.h"
#include "D3DResources.h"
#include "UISceneTextures.h"
#include "UISceneConsole.h"
#include "MauiEvent.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenebar_fixture.h"

namespace scenebar {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
};
struct Native : ID3DDeviceResources {
    uiscene::Memory io;
    SceneTextures queue;
    SceneStackHost host{io};
    SceneStack stack{host};
    Element* element=nullptr;
    Element other;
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
        Check(element && element->kind==Kind::Bar && element->style.barInteractive==(config.Interactive()==1));
        for (int k=1;k<=23;++k) element->events[k].push_back({"test",""});
        stack.Update(config.Elapsed());
    }
    ~Native() {
        queue.Release();
        stack.Clear();
        Check(!host.capture || host.capture==&other);
        for (auto& reference:retained) Check(reference.expired());
    }
    void Finish() {
        queue.Finalize(this,[this](Element& item) { Check(&item==element);Refresh(); });
    }
    void Refresh() { UIStatusBar::Refresh(*element,this,&queue); }
    void Change() {
        auto& s=element->style;
        s.opacity=.625f;s.barDirection=int(config.i%4);
        s.barAdjustUV=!config.Adjust();s.barStep=9.5f;s.color=~config.Color();
    }
    bool Event(U type,U key,float x,float y) {
        MauiEvent event;
        event.type=EMauiEventType(type);event.keyCode=key;
        event.x=x;event.y=y;
        return UIStatusBar::Handle(*element,event,host.capture,
            [this](Element& item,const MauiEvent& e,const char*,const char*) {
                Check(&item==element);
                return scenebar::Action(e.type,Bits(item.style.fill),item.buttonPressed,
                                        host.capture==element?1:host.capture?2:0);
            });
    }
    void Report() {
        auto& s=element->style;
        State(s.image.sheet?static_cast<const Sheet&>(*s.image.sheet).id:0,
              Bits(s.opacity),s.color,Bits(s.barStep),s.barDirection,s.barAdjustUV,
              Bits(s.fill),U(queue.Names().size()),U(queue.WidgetCount()));
    }
};
} // namespace scenebar
int main(int argc,char** argv) { return scenebar::Run<scenebar::Native>(argc,argv); }