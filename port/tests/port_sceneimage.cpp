#include "shape_batch.h"
#include "../src/moho/UISceneImageDraw.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/UISceneTextures.h"
#include "../src/moho/UISceneStack.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "sceneimage_fixture.h"

namespace sceneimage {
using namespace Moho;
using namespace Moho::ui;
struct Sheet : ID3DTextureSheet {
    U id=serial;
    gpg::Vector3 GetSize() const override { Size();return {config.SheetX(),config.SheetY(),0}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Get();return {}; }
    bool Lock(U& pitch,void*& dst) override { return sceneimage::Lock(pitch,dst); }
    bool Unlock() override { return sceneimage::Unlock(); }
};
struct Batch : shapes::Session {
    void SetSheet(const std::shared_ptr<ID3DTextureSheet>& value) { sceneimage::Draw(static_cast<Sheet&>(*value).id); }
    void Select(const char* name) { Shader(name); }
};
struct Native : ID3DDeviceResources {
    SceneTextures queue;
    uiscene::Memory io;
    SceneStackHost host{io};
    SceneStack stack{host};
    Element* element=nullptr;
    std::weak_ptr<Sheet> retained[16];
    std::shared_ptr<ID3DTextureSheet> New() {
        Check(serial<16);
        auto sheet=std::make_shared<Sheet>();
        retained[serial]=sheet;
        return sheet;
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && !fallback);
        return Load(name)?New():nullptr;
    }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U width,U height,U format,bool dynamic) override {
        Check(!dynamic);
        Create(width,height,format);
        return New();
    }
    SceneImage& Image() { return element->style.image; }
    Native() {
        io.data=config.Make();
        host.device=this;
        host.textures=&queue;
        host.width=int(config.ScreenWidth());
        host.height=int(config.ScreenHeight());
        Collect(config.Queued());
        auto* scene=stack.Load("alias","ui");
        Check(scene);
        element=scene->Find(9u);
        Check(element && !element->enabled && element->mUnknown18==0x11223344 && element->mUnknown1C==0xaabbccdd);
        Check(Image().tiled==(config.Tiled()==1) && !Image().hasPivot && !Image().hasUVPivot);
    }
    ~Native() {
        queue.Release();
        stack.Clear();
        for (auto& reference:retained) Check(reference.expired());
    }
    void Collect(bool on) { queue.collecting=on; }
    void Finish() {
        queue.Finalize(this,[this](Element& item) { Check(&item==element);Refresh(); });
    }
    void Set(const char* name) {
        Image().SetTexture(*element,this,name,&queue,config.ScreenWidth(),config.ScreenHeight());
    }
    void Refresh() { Image().Refresh(*element,this,&queue,config.ScreenWidth(),config.ScreenHeight()); }
    void SetPixels() {
        Image().SetPixels(*element,*this,config.Width(),config.Height(),src.data(),src.size());
        auto copy=*element;
        Check(copy.style.image.sheet==Image().sheet);
        copy.style.image.scroll.x=101;
        copy.style.image.uvPivot.x=17;
        copy.style.uv.x0=-100;
        Check(Image().scroll.x!=101 && Image().uvPivot.x!=17 && element->style.uv.x0!=-100);
        Image().SetPixels(*element,*this,~0u,~0u,src.data(),src.size());
        Image().SetPixels(*element,*this,3,3,src.data(),35);
        Image().SetPixels(*element,*this,1,1,nullptr,4);
    }
    void Report() {
        auto& s=element->style;
        State(s.textures[0].c_str(),Image().sheet?static_cast<Sheet&>(*Image().sheet).id:0,
              Bits(s.opacity),s.color,&s.uv,U(queue.Names().size()),U(queue.WidgetCount()));
    }
    void Update() {
        Image().scroll={config.SpeedX(),config.SpeedY()};
        Image().uvAngle=config.UVRotation();
        element->style.opacity=config.Opacity();
        element->style.color=config.Color();
        if (config.Pivot()) {
            Image().hasPivot=true;
            Image().pivot={27.75f,-.5f};
        }
        if (config.UVPivot()) Image().SetUVPivot({.5f,-1.f});
        element->enabled=true;
        stack.Update(config.Elapsed());
    }
    void Render() {
        Batch batch;
        std::function<void(const Element&,Batch&)> surface;
        if (config.Custom()) surface=[](const Element&,Batch&) { Custom(); };
        DrawImage(batch,*element,Image().sheet,surface);
        batch.Flush();
    }
};
} // namespace sceneimage
int main(int argc,char** argv) { return sceneimage::Run<sceneimage::Native>(argc,argv); }