#pragma once
#include "../src/moho/TerrainDraw.h"
#include "terrainupload_fixture.h"

namespace terraingpu {
struct Pixel final : gpg::gal::Texture {
    U id;
    explicit Pixel(U key):Texture(gpg::gal::TextureContext{}),id(key) {}
    gpg::gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return false; }
    void Bind(U stage) override { Bound(id,stage); }
};
struct Sheet final : Moho::ID3DTextureSheet {
    U id;
    explicit Sheet(U key):id(key) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override {
        Resolve(id);
        return std::make_shared<Pixel>(id);
    }
};
struct Library final : Moho::ID3DDeviceResources,Moho::ShaderBindings {
    std::vector<U> stages[22];
    Moho::ShaderStates samplers[22];
    std::shared_ptr<Moho::ID3DTextureSheet> LoadTexture(const char* path,
            Moho::ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && fallback);
        return std::make_shared<Sheet>(LoadPath(path));
    }
    int GetProgram(const std::string& file,const std::string& name,const Moho::ShaderDefines& defs,
                   const std::string& state,U type,bool a,bool b) override {
        alpha=false;
        for (auto& d:defs) Define(d.first.c_str(),d.second.c_str());
        return Program(file.c_str(),name.c_str(),state.c_str(),type,a,b);
    }
    Moho::ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        auto i=Binding(id,name.c_str(),sampler.c_str());
        stages[i].assign(stageWords[i],stageWords[i]+StageCount(i,serial));
        return {stages+i,samplers+i};
    }
    void SetViewProjection(const gpg::Matrix4& m) override { Constant(10,&m,16); }
    void SetTextureScroll(float x,float y) { float v[]{x,y}; Constant(11,v,2); }
    void SetLight(const gpg::Vector4& p,const gpg::Vector4& d) {
        Constant(12,&p,4);
        Constant(13,&d,4);
    }
    void SetProgram(int p) override { calls.insert(calls.end(),{14,U(p)}); }
    void SetSampler(U stage,const Moho::ShaderStates* s) override { Sampler(stage,U(s-samplers)); }
    bool AlphaBlend(const std::string&) const { return blend; }
    bool AlphaTest(int id) const { return Test(id); }
    void Trace(const Moho::TerrainSurface& s,const Moho::TerrainMaterial& m) {
        for (bool flag:{s.blend,s.alphaTest,m.water,m.infinite,m.reflect}) Print(U(flag));
        for (auto& t:s.textures) Print(t?static_cast<Sheet&>(*t).id:0u);
        for (auto* pass:{&s.decals,&s.base,&s.light,&s.z,&s.depth,&s.visibility}) {
            Print(U(pass->program));
            if (pass->program!=-1) for (U i=0;i<22;++i)
                Check(pass->bindings[i].stages==stages+i && pass->bindings[i].sampler==samplers+i);
        }
    }
};
} // namespace terraingpu
