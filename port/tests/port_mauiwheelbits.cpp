#include "mauitextures_native.h"
#include "mauiwheelbits_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiBitmapLua.h"
#include "../src/moho/MauiWheelBits.h"
#include "../src/moho/MauiWheelBitsLua.h"
#include "../src/moho/D3DResources.h"
#include "gpg/Texture.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Texture : gpg::gal::Texture {
    Texture(U width,U height) : gpg::gal::Texture({}) {
        context_.width=width;
        context_.height=height;
    }
    gpg::gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { std::abort(); }
    bool Unlock(U) override { std::abort(); }
    void Bind(U) override { std::abort(); }
};
struct Sheet : ID3DTextureSheet {
    std::shared_ptr<Texture> texture;
    Sheet(U width,U height) : texture(std::make_shared<Texture>(width,height)) {}
    gpg::Vector3 GetSize() const override { std::abort(); }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override {
        std::printf(" get");
        return texture;
    }
};
struct Resources : ID3DDeviceResources {
    std::shared_ptr<Sheet> first=std::make_shared<Sheet>(128,96),second=std::make_shared<Sheet>(101,511);
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        return Load(path,watcher!=nullptr,fallback)?second:first;
    }
};
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf(" {%s}",text.c_str());
    }
};
struct Native : maui64::TextureState {
    Resources resources;
    shapes::Session batch;
    CMauiWheelBits* wheel=nullptr;
    Native() {
        MAUI_RegisterBitmapMethods(vm.Get(),&cache);
        MAUI_RegisterWheelBitsMethods(vm.Get(),&resources);
    }
    void Start() {
        wheel=dynamic_cast<CMauiWheelBits*>(root->mChildren.front());
        Check(wheel && wheel->GetDerivedObjectRef().mObj==wheel);
        Check(wheel->GetClass()==gpg::RTYPE_Of<CMauiWheelBits>());
        Check(!std::strcmp(wheel->GetClass()->GetName(),"CMauiWheelBits"));
    }
    void Read(U i) {
        const auto& sheet=wheel->mTextureSheet;
        Check(resources.first.use_count()==1+(sheet==resources.first));
        Check(resources.second.use_count()==1+(sheet==resources.second));
        auto& l=wheel->mLayers;
        auto& v=wheel->mVertices;
        auto& q=wheel->mIndices;
        Trace(U(wheel->mColorLayer),wheel->mLayerColor,sheet==resources.first?1:sheet?2:0,
              U(l.size()),U(l.capacity()),U(v.size()),U(v.capacity()),U(q.size()),U(q.capacity()),
              l.data(),v.data(),q.data());
        if (i%37==0) { Log log;wheel->Dump(); }
    }
    void Add() {
        for (U j=0;j<wheel->mLayers.size();++j) wheel->AddGeometry(j);
    }
    void Wrap() {
        while (wheel->mVertices.size()<=16384*4) wheel->AddGeometry(0);
        Wrapped(U(wheel->mVertices.size()),U(wheel->mIndices.size()),wheel->mIndices.data());
    }
    void Draw() { wheel->Draw(batch,1);batch.Flush(); }
    void End() {
        root->Destroy();
        Check(wheel->mDestroyed);
        owner.Collect();
        Check(resources.first.use_count()==1 && resources.second.use_count()==1);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
