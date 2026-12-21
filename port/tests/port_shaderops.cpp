#include "../src/moho/ShaderPrograms.h"
#include "shaderops_fixture.h"

namespace shaderops {
using namespace Moho;
template<size_t N> static ShaderStates States(const State (&list)[N]) {
    ShaderStates entries;
    for (auto e:list) entries.push_back({e.state,e.value,e.extra});
    return entries;
}
struct Library final : ShaderPrograms {
    ShaderStates extras=States(extra);
    Library() {
        mPresets.renderStates.emplace("Blend",States(render));
        mPresets.samplers.emplace("Linear",States(sampler));
    }
    IDirect3DDevice9* Device() const override { return reinterpret_cast<IDirect3DDevice9*>(&device); }
    ID3DXEffectStateManager* Manager() const override {
        return reinterpret_cast<ID3DXEffectStateManager*>(&manager);
    }
    void Load() override { std::abort(); }
    void Activate(Variant&) override { std::abort(); }
    bool Compile(Variant& v,bool fromCache) override {
        Expect(!fromCache);
        if (!CompileTrace(v.path.c_str(),v.technique.c_str(),v.flags,v.option,v.defines)) return false;
        v.vertex.reset(reinterpret_cast<IDirect3DVertexShader9*>(NewObject()));
        if (!missingStage) v.pixel.reset(reinterpret_cast<IDirect3DPixelShader9*>(NewObject()));
        v.layout.vertexSamplers.emplace("Color",Stages{0,1,2});
        v.layout.pixelSamplers.emplace("Diffuse",Stages{created,1,4});
        return true;
    }
};
static std::unique_ptr<Library> lib;
static const std::vector<U>* remembered;
static void Start() {}
static void Begin() {
    remembered=nullptr;
    lib=std::make_unique<Library>();
}
static int FindProgram(const std::string& file,const std::string& tech,const Defines& defs,
                   const std::string& state,U flags,bool opt,bool globals) {
    int id=lib->GetProgram(file,tech,defs,state,flags,opt,globals);
    Emit('i',id);
    return id;
}
static void Global(const std::string& name,const std::string& value,const Names& names) {
    Emit('g',lib->SetGlobalDefine(name,value,names));
}
static void Bind(int p,const char* name,const char* samplerName) {
    auto b=lib->GetBinding(p,name,samplerName);
    Expect(b.stages);
    Describe(b.stages->data(),b.stages->data()+b.stages->size(),b.sampler!=nullptr,
             remembered==b.stages);
    if (!p && !remembered) remembered=b.stages;
}
static void Set(int p) { lib->SetProgram(p); }
static void Query(int p,const Defines& defs,const std::string& state) {
    Emit('q',lib->AlphaBlend(p),lib->AlphaTest(p),lib->AlphaBlend(state),lib->AlphaTest(defs,state));
}
static void Apply() { lib->ApplyRenderStates(lib->extras); }
static void Override(bool on) { lib->SetOverride(on ? &lib->extras : nullptr); }
static void Filter(U level) {
    lib->SetAnisotropicFiltering(level);
    lib->SetSampler(2,&lib->Presets().samplers.at("Linear"));
    lib->SetSampler(0,nullptr);
}
static void Mip(U i,U m,float b) { lib->SetMipLevels(i,m,b); }
static void Recompile() { lib->Recompile(); }
static void End() { lib.reset(); }
} // namespace shaderops
#include "shaderops_script.inc"
int main(int argc,char** argv) { return shaderops::Run(argc>1 ? std::atoi(argv[1]) : 1024); }
