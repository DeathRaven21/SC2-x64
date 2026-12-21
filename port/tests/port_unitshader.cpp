#include "../src/moho/UnitApply.h"
#include "unitshader_fixture.h"

namespace unitmaterial {
using namespace Moho;
namespace gal=gpg::gal;
struct Pixel final : gal::Texture {
    U id;
    explicit Pixel(U n):gal::Texture(gal::TextureContext{}),id(n) {}
    gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return false; }
    void Bind(U s) override { Bound(id,s); }
};
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U n):id(n) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gal::Texture> GetTexture() const override {
        Resolve(id);return std::make_shared<Pixel>(id);
    }
};
struct Color final : gal::RenderTarget {
    U id;
    explicit Color(U n):id(n) {}
    void Bind(U s) override { Bound(id,s); }
    void* GetDC() const override { return nullptr; }
};
struct Depth final : gal::DepthStencilTarget {
    void Bind(U s) override { Bound(14,s); }
};
struct Library final : ShaderBindings {
    std::vector<U> stages[14];
    ShaderStates samplers[14];
    Library* GetPipelineState() { return this; }
    void ClearTexture(U s) { Bound(0,s); }
    int GetProgram(const std::string& file,const std::string& technique,const ShaderDefines& d,
                   const std::string& state,U flags,bool opt,bool global) override {
        for (auto& item:d) { Field(item.first.c_str());Field(item.second.c_str()); }
        return Program(file.c_str(),technique.c_str(),state.c_str(),flags,opt,global);
    }
    ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        auto i=Bind(id,name.c_str(),sampler.c_str())%14;
        stages[i].clear();
        for (U j=0;j<StageCount(i);++j) stages[i].push_back(Stage(i,j));
        return {stages+i,samplers+i};
    }
    void SetProgram(int p) override { Use(p); }
    void SetSampler(U stage,const ShaderStates* s) override { Sampler(stage,U(s-samplers)); }
};
void Run(const Input&) {
    Library lib;
    UnitSurface material;
    material.file="unit.hlsl";
    material.technique="Unit";
    material.state="DefaultState";
    material.defines=Defines();
    material.mode=serial%4;
    material.alpha=Alpha();
    for (U i=0;i<8;++i) material.samplers[i]="s"+std::to_string(i);
    for (U i=0;i<12;++i) if (Texture(i))
        (i<8?material.textures[i]:material.lighting[i-8])=std::make_shared<Sheet>(i+1);
    Color shadow(13),fog(15);
    Depth depth;
    Exercise([&](U p,U w,U l,U flags) { return material.Compile(lib,p,w,l,flags); },
        [&](U l,U w,U flags,U sh,bool f,bool z) {
            draw::UnitInputs in{sh==1?&shadow:nullptr,sh==2?&depth:nullptr,f?&fog:nullptr,z};
            draw::ApplyUnit(lib,lib,material,l,w,flags,in);
        });
}
} // namespace unitmaterial
int main(int argc,char** argv) { return unitmaterial::Loop(argc,argv,unitmaterial::Run); }