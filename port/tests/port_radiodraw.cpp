#include "shape_batch.h"
#include "UISceneCheckboxDraw.h"
#include "UISceneRadio.h"
#include "D3DResources.h"
#include "UISceneTextures.h"
#include "UISceneStack.h"
#include "UISceneConsole.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "radiodraw_fixture.h"

namespace radiodraw {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
};
struct Batch : shapes::Session {
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) { radiodraw::Draw(static_cast<Sheet&>(*value).id); }
};
struct Native : ID3DDeviceResources {
    SceneTextures queue;
    SceneRadio radio;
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
        io.data=config.Make(4);
        host.device=this;
        radio.BindTextures(this,&queue);
        host.textures=&queue;
        host.width=1280;
        host.height=720;
        queue.collecting=config.Queued();
        radio.actions=[](auto&,const MauiEvent& e,const char*,const char*) {
            return radiodraw::Event(false,e.type,e.keyCode,Bits(e.x),Bits(e.y));
        };
        radio.dispatch=[](auto&,const MauiEvent& e) {
            return radiodraw::Event(true,e.type,e.keyCode,Bits(e.x),Bits(e.y));
        };
        auto* scene=stack.Load("alias","ui");
        Check(scene);
        element=scene->Find(9u);
        Check(element && element->kind==Kind::Toggle && element->enabled);
        Check(element->checked==(config.Checked()==1));
        for (int k=1;k<=23;++k) element->events[k].push_back({"test",""});
        stack.Update(config.Elapsed());
        auto* group=scene->Find(101u);
        Check(group && group->kind==Kind::RadioGroup);
        Check(group->style.radioAxis==int(config.i%5));
        Check(group->radioSelection==(config.i%2?0:-1));
    }
    ~Native() {
        queue.Release();
        stack.Clear();
        for (auto& reference:retained) Check(reference.expired());
    }
    void Finish() {
        queue.Finalize(this,[this](Element& item) { Check(&item==element);Refresh(); });
    }
    void Refresh() { radio.Refresh(*element); }
    void Select(bool value) { radio.Select(*element,value); }
    void SetState(int state) { radio.SetState(*element,state); }
    void Enable() { radio.EnableButton(*element,true); }
    void Change() {
        element->skipHit=config.i%11==3;
        radio.EnableButton(*element,!config.Disabled());
        element->style.color=config.Color()+42;
        if (config.Pivot()) {
            element->style.image.hasPivot=true;
            element->style.image.pivot={27.75f,-.5f};
        }
    }
    bool Event(U type,U key,float x,float y) {
        MauiEvent e;
        e.type=EMauiEventType(type);
        e.keyCode=key;
        e.x=x;e.y=y;
        return radio.Handle(*element,e);
    }
    void Report() {
        auto& s=element->style;
        State(s.textures[8].c_str(),s.image.sheet?static_cast<Sheet&>(*s.image.sheet).id:0,
              Bits(s.opacity),s.color,&s.uv,U(queue.Names().size()),U(queue.WidgetCount()));
        std::printf(" skip%u",unsigned(element->skipHit));
        Data(element->buttonState,element->enabled,element->checked,element->buttonPressed);
    }
    void Render() {
        Batch batch;
        DrawButtonQuad(batch,*element,element->style.image.sheet);
        batch.Flush();
    }
};
} // namespace radiodraw
int main(int argc,char** argv) { return radiodraw::Run<radiodraw::Native>(argc,argv); }