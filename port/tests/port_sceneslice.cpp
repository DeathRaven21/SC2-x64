#include "shape_batch.h"
#include "UISceneSlice.h"
#include "UISceneTextures.h"
#include "UISceneStack.h"
#include "UISceneDraw.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "sceneslice_fixture.h"

namespace sceneslice {
using namespace Moho;
using namespace Moho::ui;
struct Sheet final:ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override {
        Measure(id);
        return {config.Width(id),config.Height(id),0};
    }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get(id);return {}; }
};
struct Batch:shapes::Session {
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) {
        sceneslice::Draw(static_cast<Sheet&>(*value).id);
    }
};
struct Native final:ID3DDeviceResources {
    SceneTextures queue;
    uiscene::Memory io;
    SceneStackHost host{io};
    SceneStack stack{host};
    Element* element=nullptr;
    std::weak_ptr<Sheet> retained[96];
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && !fallback);
        if (!Load(name)) return {};
        auto sheet=std::make_shared<Sheet>();
        retained[serial]=sheet;
        return sheet;
    }
    SceneSlice& Slice() { return element->style.widget.Slice(); }
    Native() {
        io.data=config.Build();
        host.device=this;
        host.textures=&queue;
        host.width=1280;
        host.height=720;
        Collect(config.Queued());
        auto* scene=stack.Load("alias","ui");
        Check(scene);
        element=scene->Find(9u);
        Check(element && SceneSlice::Count(element->kind)==config.Count());
        Check(element->style.widget.GetSlice());
    }
    ~Native() {
        queue.Release();
        stack.Clear();
        for (auto& reference:retained) Check(reference.expired());
    }
    void Collect(bool on) { queue.collecting=on; }
    void Finish() { queue.Finalize(this,[this](Element& e) { Check(&e==element);Refresh(); }); }
    void Refresh() { Slice().Refresh(*element,this,&queue); }
    void Set(const Paths& names) { Slice().SetTextures(*element,names,this,&queue); }
    void Report() {
        auto& style=element->style;
        State(Bits(style.opacity),style.color,U(queue.Names().size()),U(queue.WidgetCount()));
        for (U j=0;j<config.Count();++j) {
            auto& sheet=Slice().sheets[j];
            Value(style.textures[j].c_str(),sheet?static_cast<Sheet&>(*sheet).id:0);
        }
    }
    void Update() {
        stack.Update(config.Elapsed());
        auto copy=*element;
        Check(copy.style.widget.GetSlice()!=&Slice() && copy.style.widget.Slice().sheets==Slice().sheets);
        copy.style.widget.Slice().sheets[0].reset();
        copy.style.textures[0].clear();
        Check(Slice().sheets[0] && !element->style.textures[0].empty());
        auto moved=std::move(copy);
        Check(!moved.style.widget.Slice().sheets[0] && moved.style.widget.Slice().sheets[1]);
        element->style.opacity=.625f;
        element->style.color=~config.Color();
    }
    void Render() {
        Batch batch;
        Slice().Draw(batch,*element);
        batch.Flush();
    }
};

// Prepare a frame with no stack or texture queue. Mutable controls keep
// their own sheets while const controls borrow the painter cache.
static void Standalone() {
    struct SilentSheet final:ID3DTextureSheet {
        gpg::Vector3 GetSize() const override { return {4,6,0}; }
        std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    };
    struct Device final:ID3DDeviceResources {
        U loads=0;
        std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher*,bool) override {
            ++loads;
            if (!std::strcmp(name,"missing")) return {};
            return std::make_shared<SilentSheet>();
        }
    } device;
    ScenePainter painter(device);
    for (auto kind:{Kind::Frame,Kind::Frame9}) {
        Element item;
        item.kind=kind;
        auto n=SceneSlice::Count(kind);
        for (U j=0;j<n;++j) item.style.textures[j]=std::to_string(n)+"_"+std::to_string(j);
        const auto& fixed=item;
        auto before=device.loads;
        Check(painter.Prepare(fixed) && painter.Prepare(fixed));
        Check(!fixed.style.widget.GetSlice() && device.loads==before+n);
        item.style.textures[1]="missing";
        Check(painter.Prepare(item) && painter.Prepare(item));
        auto* slice=item.style.widget.GetSlice();
        Check(slice && slice->sheets[0] && !slice->sheets[1] && device.loads==before+2*n);
    }
}
} // namespace sceneslice
int main(int argc,char** argv) {
    sceneslice::Standalone();
    return sceneslice::Run<sceneslice::Native>(argc,argv);
}
