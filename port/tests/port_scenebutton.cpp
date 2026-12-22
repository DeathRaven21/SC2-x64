#include "shape_batch.h"
#include "UISceneCheckboxDraw.h"
#include "UISceneButton.h"
#include "D3DResources.h"
#include "UISceneTextures.h"
#include "UISceneStack.h"
#include "UISceneConsole.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenebutton_fixture.h"

namespace scenebutton {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
};
struct Batch : shapes::Session {
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) { scenebutton::Draw(static_cast<Sheet&>(*value).id); }
};
struct Native : ID3DDeviceResources {
    SceneTextures queue;
    SceneButton button;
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
        host.device=button.device=this;
        host.textures=button.textures=&queue;
        host.width=1280;
        host.height=720;
        queue.collecting=config.Queued();
        button.actions=[](auto&,const MauiEvent& e,const char*,const char*) {
            return scenebutton::Event(false,e.type,e.keyCode,Bits(e.x),Bits(e.y));
        };
        button.dispatch=[](auto&,const MauiEvent& e) {
            return scenebutton::Event(true,e.type,e.keyCode,Bits(e.x),Bits(e.y));
        };
        auto* scene=stack.Load("alias","ui");
        Check(scene);
        element=scene->Find(9u);
        Check(element && element->kind==Kind::Button && element->enabled);
        for (int k=1;k<=23;++k) element->events[k].push_back({"test",""});
        stack.Update(config.Elapsed());
    }
    ~Native() {
        queue.Release();
        stack.Clear();
        for (auto& reference:retained) Check(reference.expired());
    }
    void Finish() {
        queue.Finalize(this,[this](Element& item) { Check(&item==element);Refresh(); });
    }
    void Refresh() { button.Refresh(*element); }
    void SetState(int state) { button.SetState(*element,state); }
    void Override() {
        auto& t=replacement;
        SetButtonTextures(*element,t[0],t[1],t[2],t[3],
                          [this](const char* s){queue.Load(this,s);},[this](Element&){Refresh();});
    }
    void Change() {
        element->enabled=!config.Disabled();
        element->style.color=config.Color()+42;
        element->style.opacity=.625f;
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
        return button.Handle(*element,e);
    }
    void Report() {
        auto& s=element->style;
        State(s.textures[8].c_str(),s.image.sheet?static_cast<Sheet&>(*s.image.sheet).id:0,
              Bits(s.opacity),s.color,&s.uv,U(queue.Names().size()),U(queue.WidgetCount()));
        Data(element->buttonState,element->enabled,element->buttonPressed);
    }
    void Render() {
        Batch batch;
        DrawButtonQuad(batch,*element,element->style.image.sheet);
        batch.Flush();
    }
};
static void RuntimeEvents() {
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime(io,display);
    Element box;
    box.kind=Kind::Button;
    box.rect={0,0,100,100};
    std::vector<int> events;
    for (int k:{21,22,23}) box.AddActions(k,{{"event","box"}});
    runtime.actions.Bind("event",[&](Element& target,const MauiEvent& event,const std::string& arg) {
        Check(&target==&box && arg=="box");
        events.push_back(event.type);
        return true;
    });
    MauiEvent event;
    event.type=MET_ButtonRelease;
    event.x=30;
    event.y=30;
    event.keyCode=1;
    Check(runtime.ticks.Dispatch(box,event) && events.empty());
    event.type=MET_ButtonDClick;
    Check(!runtime.ticks.Dispatch(box,event) && box.buttonPressed);
    event.type=MET_ButtonRelease;
    Check(runtime.ticks.Dispatch(box,event) && !box.buttonPressed);
    Check(events==std::vector<int>({22}));
    box.enabled=false;
    event.type=MET_ButtonPress;
    Check(!runtime.ticks.Dispatch(box,event) && !box.buttonPressed);
}
} // namespace scenebutton
int main(int argc,char** argv) {
    scenebutton::RuntimeEvents();
    return scenebutton::Run<scenebutton::Native>(argc,argv);
}