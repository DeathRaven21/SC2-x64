#include "meshbind_fixture.h"
#include "MeshInstance.h"
#include "MeshSettings.h"
#include "D3DDevice.h"
#include "ScmFactory.h"
#include "ShaderPrograms.h"

namespace meshbind {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U n):id(n) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
using Ref=std::shared_ptr<ID3DTextureSheet>;
static Ref Make(U id) { return id ? std::make_shared<Sheet>(id) : nullptr; }
static U Id(const Ref& sheet) { return sheet ? static_cast<Sheet&>(*sheet).id : 0; }

struct Resources final : D3DDeviceServices {
    void RestoreResources(bool) override { std::abort(); }
    void LoseResources() override { std::abort(); }
    void ShutdownResources() override { std::abort(); }
    void ResetCache() override { std::abort(); }
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { std::abort(); }
    Ref CreateTexture(U,U,U,bool) override { std::abort(); }
    Ref LoadTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        return Make(Texture(false,path,watcher!=nullptr,fallback));
    }
    Ref LoadDeferredTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        return Make(Texture(true,path,watcher!=nullptr,fallback));
    }
};
struct Shaders final : ShaderPrograms {
    bool Compile(Variant&,bool) override { std::abort(); }
    void Activate(Variant&) override { std::abort(); }
    void Load() override { std::abort(); }
};
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native final : ResourceFactoryHost {
    Spec spec;
    std::shared_ptr<RScmResource> model;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>() && watcher);
        return model;
    }
    static void Setup() {
        SCM_RegisterReflection();
        auto& device=CD3DDevice::Get();
        device.mResources=std::make_unique<Resources>();
        device.mShaders=std::make_unique<Shaders>();
    }
    static void Finish() {
        auto& device=CD3DDevice::Get();
        device.mShaders.reset();
        device.mResources.reset();
    }
    static void Trace(const Mesh::Level& level) {
        auto& sets=level.materials;
        std::printf(" [%u,%u]",U(sets.size()),U(sets.capacity()));
        for (auto& set:sets) {
            std::printf(" [%u,%u]",U(set.size()),U(set.capacity()));
            for (auto& p:set) {
                auto& m=*p;
                Material(m.file.c_str(),m.technique.c_str(),m.state.c_str(),m.mode,m.setOrdinal,
                    m.blend,m.alpha,m.animateUV,m.firstIndex,m.indexCount,m.firstVertex,m.vertexCount);
                for (auto& d:m.defines) std::printf("|%s=%s",d.first.c_str(),d.second.c_str());
                for (auto& s:m.samplers) std::printf("|%s",s.c_str());
                for (auto& r:m.textures) std::printf(".%u",Id(r));
                for (auto& r:m.lighting) std::printf(".%u",Id(r));
                std::putchar('}');
            }
        }
    }
    void Direct(const MeshMaterialPtr& replacement) {
        requests=0;
        draw::MeshRenderer renderer;
        renderer.Tree().Resize(128,128);
        meshactor::Request r(trial%5);
        meshactor::Sample sample;
        draw::MeshSettings::dissolve=sample.dissolve;
        float cutoff=sample.Cutoff(sample.levels-1);
        auto actor=renderer.Create(r.tick,r.color,{r.scale[0],r.scale[1],r.scale[2]},
                                   r.animated,cutoff,model,Override()?replacement:nullptr);
        Check(actor && actor->entry.Attached() && renderer.Meshes().Size()==0);
        auto& m=actor->model;
        Check(m.body && m.manipulators.size()==1 && m.pose.mMesh==(r.animated?model:nullptr));
        meshactor::Trace(m.tick,m.body->primaryColor,m.body->secondaryColor,&m.body->axes,m.castShadow,
            m.Animated(),m.body->poseDirty,U(m.pose.mBoneCount),floats::Bits(m.pose.mScale),
            floats::Bits(actor->Order()),m.manipulators.mStart);
        auto& resource=*actor->Resource();
        Check(!resource.Blueprint() && resource.Levels().size()==1);
        auto& level=*resource.Levels()[0];
        Check(!level.blueprint && !level.primary && !level.last && level.owner==&resource);
        Check(level.geometry==model && level.cutoff==cutoff);
        Trace(level);
        auto scaled=model->Bounds();
        for (U i=0;i<3;++i) {
            scaled.low[i]*=r.scale[i];
            scaled.high[i]*=r.scale[i];
        }
        m.transform.position={1,2,3};
        auto bounds=actor->Bounds();
        auto expected=draw::TransformBox(scaled,m.transform);
        Check(!std::memcmp(&bounds.box,&expected,sizeof expected));
        Check(bounds.radius==model->Size()*std::max({r.scale[0],r.scale[1],r.scale[2]})*.5f);
        level.Reset();
        Check(actor->Bounds().radius==0 && SampleModelBounds(m).radius==0);
        actor.reset();
        Check(renderer.Empty());
    }
    void Test() {
        model=RScmResource::Create("/a.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(model));
        RMeshBlueprint bp{"test",&spec};
        auto& lod=bp.mLODs.emplace_back();
        lod.mMeshName="/a.scm";
        lod.mOrdinal=int(Ordinal());
        for (U i=0;i<SetCount();++i) {
            auto& set=lod.mMaterialSets.emplace_back();
            for (U j=0;j<Count(i);++j) {
                auto& m=set.mMaterials.emplace_back();
                std::string* fields[]={&m.mDiffuseName,&m.mDiffuseSampler,&m.mNormalName,&m.mNormalSampler,
                    &m.mMaskName,&m.mMaskSampler,&m.mTeamName,&m.mTeamSampler,&m.mRampName,&m.mRampSampler,
                    &m.mDamageName,&m.mDamageSampler,&m.mDetailName,&m.mDetailSampler,&m.mEffectName,
                    &m.mEffectSampler,&m.mShaderFile,&m.mShaderPrefix,&m.mShaderMacros,&m.mShaderState};
                auto values=Fields(i,j);
                for (U k=0;k<20;++k) *fields[k]=values[k];
                m.mSetOrdinal=int(Ordinal(i,j));
            }
        }
        auto replacement=std::make_shared<MeshMaterial>();
        replacement->mode=trial%4;
        replacement->firstIndex=99;
        replacement->firstVertex=42;
        replacement->setOrdinal=-3;
        for (U i=0;i<4;++i) replacement->lighting[i]=Make(Lighting(i));
        {
            Mesh mesh(*this,{&bp,Override()?replacement:nullptr,false});
            Trace(*mesh.Levels()[0]);
            mesh.OnChanged("/a.scm");
            auto& level=*mesh.Levels()[0];
            Trace(level);
            level.Reset();
            Check(level.primary==model && !level.geometry && !level.blueprint);
            Trace(level);
        }
        Direct(replacement);
        Check(model.use_count()==1 && replacement.use_count()==1);
    }
};
} // namespace meshbind
int main(int argc,char** argv) { return meshbind::Run<meshbind::Native>(argc,argv); }
