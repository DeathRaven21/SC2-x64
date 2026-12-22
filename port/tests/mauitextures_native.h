#pragma once
#include "mauicontrol_native.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/MauiControlLua.h"

namespace maui64 {
struct Textures : Moho::ResourceFactoryHost {
    void Register(Moho::ResourceFactoryBase&) override {}
    void Unregister(Moho::ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path,Moho::ResourceWatcher* w,gpg::RType* type) override {
        mauitest::Check(!w && type==gpg::RTYPE_Of<Moho::SBatchTextureData>());
        if (!std::strcmp(path,"missing.dds")) return {};
        unsigned char bytes[256]{};
        auto data=std::make_shared<Moho::SBatchTextureData>();
        mauitest::Check(data->Assign(16,16,bytes,64));
        return data;
    }
};
struct TextureState : State {
    Textures textures;
    Moho::BatchTextureCache cache{&textures};
    Moho::MauiControlLua owner{vm.Get()};
    Moho::CMauiControl* root=nullptr;
    TextureState() {
        Moho::BATCHTEXTURE_RegisterReflection();
        Run("root={}");
        root=&owner.Create<Moho::CMauiControl>(Global("root"));
        root->mRootFrame=root;
    }
};
} // namespace maui64
