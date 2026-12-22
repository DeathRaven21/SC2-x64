#include "UISceneTextures.h"
#include "UIScene.h"
#include "D3DResources.h"
#include "scenetextures_fixture.h"

namespace scenetextures {
using namespace Moho;
struct Item : DeferredResource {
    U when=0;
    bool IsReady() const override { return clockTick>=when; }
    const char* GetName() const override { return ""; }
};
struct Texture : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Native : ID3DDeviceResources {
    ui::Element controls[13];
    std::shared_ptr<int> owners[13];
    Texture textures[17];
    ui::SceneTextures scenes;
    Native() { for (auto& owner:owners) owner=std::make_shared<int>(); }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        Require(!watcher && !fallback);
        U k=Loaded(path);
        if (!k) return {};
        return std::shared_ptr<ID3DTextureSheet>(owners[k],textures+loads%17);
    }
    std::shared_ptr<DeferredResource> RequestTexture(const char* name) override {
        auto item=std::make_shared<Item>();
        item->when=Request(name);
        return item->when?item:nullptr;
    }
    void Begin() { scenes.collecting=true; }
    void Queue(const std::string& name,U index,bool plain) {
        if (plain) scenes.Queue(name);
        else scenes.Queue(name,controls[index]);
    }
    void Report() {
        State(U(scenes.Names().size()),U(scenes.WidgetCount()),U(scenes.Handles().size()),U(scenes.SheetCount()));
    }
    void Load(const char* name) { scenes.Load(this,name); }
    void Preload() { scenes.Preload(this); }
    void Tick() {}
    bool Ready() const { return scenes.Ready(); }
    void Clear() { scenes.ClearPending(); }
    void Finalize() {
        scenes.Finalize(this,[this](ui::Element& control) {
            Require(!scenes.collecting);
            Notify(U(&control-controls),U(scenes.SheetCount()),U(scenes.Handles().size()));
        });
        Require(!scenes.collecting);
    }
    void Release() {
        scenes.Release();
        for (auto& owner:owners) Require(owner.use_count()==1);
    }
};
} // namespace scenetextures
int main(int argc,char** argv) { return scenetextures::Exercise<scenetextures::Native>(argc,argv); }
