#include "../src/moho/UnitSurface.h"
#include "unitmaterial_fixture.h"

namespace unitmaterial {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U n):id(n) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool IsReady() const override { return Ready(id); }
};
struct Library final : ID3DDeviceResources,ShaderBindings {
    std::vector<U> stages[14];
    ShaderStates sampler[14];
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
    std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(const char* path,
            ResourceWatcher* watcher,bool fallback) override {
        U id=Load(path,watcher!=nullptr,fallback);
        return id?std::make_shared<Sheet>(id):nullptr;
    }
    bool AlphaBlend(const std::string&) { Field("blend");return Blend(); }
    bool AlphaTest(const ShaderDefines&,const std::string& s) {
        Field("alpha");Field(s.c_str());return Alpha();
    }
    ShaderBinding GetBinding(int p,const std::string& name,const std::string& s) override {
        auto i=Bind(p,name.c_str(),s.c_str());
        Check(i<14);
        return {stages+i,sampler+i};
    }
};
void Run(const Input& input) {
    Library lib;
    RMeshMaterialBlueprint m;
    std::string* fields[]={&m.mDiffuseName,&m.mDiffuseSampler,&m.mNormalName,&m.mNormalSampler,
        &m.mMaskName,&m.mMaskSampler,&m.mTeamName,&m.mTeamSampler,&m.mRampName,&m.mRampSampler,
        &m.mDamageName,&m.mDamageSampler,&m.mDetailName,&m.mDetailSampler,&m.mEffectName,
        &m.mEffectSampler,&m.mShaderFile,&m.mShaderPrefix,&m.mShaderMacros,&m.mShaderState};
    for (U i=0;i<20;++i) *fields[i]=input.text[i];
    m.mSetOrdinal=input.ordinal;
    UnitSurface material;
    material.Prepare(m,lib,lib,input.watcher?reinterpret_cast<ResourceWatcher*>(&m):nullptr);
    Field(material.file.c_str());Field(material.technique.c_str());Field(material.state.c_str());
    for (auto& pair:material.defines) { Field(pair.first.c_str());Field(pair.second.c_str()); }
    Flags(material.blend,material.alpha,material.animateUV);
    Flags(material.mode,material.setOrdinal);
    for (auto& name:material.samplers) Field(name.c_str());
    for (auto& tex:material.textures) Flags(tex?static_cast<Sheet*>(tex.get())->id:0);
    for (auto& p:material.passes) {
        for (auto id:p.programs) Check(id==-1);
        Check(!p.bound);
    }
    auto& pass=material.passes[serial%6];
    pass.Bind(lib,material,-1);
    Check(!pass.bound);
    pass.Bind(lib,material,serial%41);
    pass.Bind(lib,material,2000);
    Check(pass.bound && binding==14);
    for (U i=0;i<14;++i) Check(pass.bindings[i].stages==lib.stages+i &&
                               pass.bindings[i].sampler==lib.sampler+i);
    Flags(material.Ready());
}
} // namespace unitmaterial
int main(int argc,char** argv) { return unitmaterial::Loop(argc,argv,unitmaterial::Run); }