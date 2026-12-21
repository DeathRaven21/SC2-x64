#include "particleprog_fixture.h"
#include "../src/moho/ParticlePrograms.h"
#include "../src/moho/D3DDevice.h"
#include <algorithm>

namespace particleprog {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U id;
    bool IsReady() const override { return Ready(id); }
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
static std::shared_ptr<Sheet> sheets[5];
static ParticleTexturePtr tex[5];
struct Host final : D3DDeviceServices {
    std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(const char* path,Moho::ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && fallback);
        return sheets[std::atoi(path)];
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U,U,U,bool) override { std::abort(); }
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
};
struct Shaders : ShaderBindings {
    std::vector<U> stages[4];
    ShaderStates samplers[4];
    int GetProgram(const std::string& path,const std::string& name,const ShaderDefines& defs,
                   const std::string& state,unsigned format,bool a,bool b) override {
        for (auto& d:defs) Define(d.first.c_str(),d.second.c_str());
        return Compile(path.c_str(),name.c_str(),state.c_str(),format,a,b);
    }
    ShaderBinding GetBinding(int program,const std::string& name,const std::string& sampler) override {
        int i=Bind(program,name.c_str(),sampler.c_str());
        stages[i]={1u+unsigned(i)};
        samplers[i]={{11u+unsigned(i),0,0}};
        return {stages+i,samplers+i};
    }
};

void Setup() {
    CD3DDevice::Get().SetResources(std::make_unique<Host>());
    for (int i=1;i<5;++i) sheets[i]=std::make_shared<Sheet>();
    std::sort(sheets+1,sheets+5,std::owner_less<std::shared_ptr<Sheet>>{});
    for (int i=1;i<5;++i) {
        sheets[i]->id=i;
        tex[i].reset(new CParticleTexture(std::to_string(i).c_str()));
    }
}

template<class T> static void Trace(const T& pg) {
    std::printf("P%d ",pg.program);
    if (pg.program!=-1)
        for (auto binding:pg.bindings)
            std::printf("%u/%u ",binding.stages->front(),binding.sampler->front().state);
}

template<std::size_t N> static void Set(ParticleSheets<N>& out,const Key& k) {
    for (std::size_t i=0;i<N;++i) out[i]=std::shared_ptr<Sheet>(sheets[k.owner[i]],sheets[k.texture[i]].get());
}
void Test(const Key& a,const Key& b) {
    Shaders shaders;
    SWorldBeam beam;
    WorldTrail trail;
    SWorldParticle particle;
    trail.order=particle.parameters[9]=a.order;
    beam.blend=trail.blend=SWorldBeam::BlendMode(a.blend);
    particle.flags[0]=a.drag;
    particle.flags[1]=a.distortion;
    particle.first=a.features;
    particle.blend=SWorldParticle::BlendMode(a.blend);
    particle.z=SWorldParticle::ZMode(a.depth);
    for (int j=0;j<3;++j) {
        particle.textures[j]=tex[a.texture[j]];
        if (j<2) beam.textures[j]=trail.textures[j]=tex[a.texture[j]];
    }

    BeamProgram bp(beam);
    bp.Compile(shaders);
    Trace(bp);
    std::printf("r%d ",bp.Ready());
    ParticleProgram pp(shaders,particle);
    Trace(pp);
    std::printf("r%d ",pp.Ready());
    TrailProgram tp(shaders,trail);
    Trace(tp);

    BeamProgram bb;
    bb.blend=SWorldBeam::BlendMode(b.blend);
    Set(bb.textures,b);
    ParticleKey pb;
    pb.drag=b.drag;
    pb.distortion=b.distortion;
    pb.order=b.order;
    pb.features=b.features;
    pb.blend=SWorldParticle::BlendMode(b.blend);
    pb.depth=SWorldParticle::ZMode(b.depth);
    Set(pb.textures,b);
    TrailKey tb;
    tb.order=b.order;
    tb.blend=bb.blend;
    tb.textures=bb.textures;
    auto& pa=pp.key;
    auto& ta=tp.key;
    std::printf("%d%d %d%d%d %d%d%d ",bp<bb,bb<bp,pa<pb,pb<pa,pa==pb,ta<tb,tb<ta,ta==tb);
    auto pc=pa;
    auto tc=ta;
    pc=pb;
    tc=tb;
    std::printf("%d%d ",pc==pb,tc==tb);
    Print(pc.order);
    Print(tc.order);
}

void Finish() {
    CD3DDevice::Get().SetResources({});
    for (auto& t:tex) t.reset();
    for (int i=1;i<5;++i) Check(sheets[i].use_count()==1);
}
} // namespace particleprog
int main(int argc,char** argv) { return particleprog::Run(argc,argv); }
