#include "meshactor_fixture.h"
#include "MeshInstance.h"
#include "MeshSettings.h"
#include "ScmFactory.h"

namespace meshactor {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native final : ResourceFactoryHost {
    std::shared_ptr<RScmResource> models[4];
    U probes=0,loads=0;
    bool missing=false;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>());
        if (watcher) ++loads;
        else ++probes;
        if (missing) return {};
        return models[Index(name)];
    }
    static void Setup() { SCM_RegisterReflection(); }
    static void Finish() {}
    void Test(const Sample& sample) {
        Spec spec;
        RMeshBlueprint bp("test",&spec);
        draw::MeshRenderer renderer;
        renderer.Tree().Resize(128,128);
        draw::MeshSettings::dissolve=sample.dissolve;
        auto create=[&](const RMeshBlueprint* blueprint,U i) {
            meshactor::Request r(i);
            return renderer.Create(*this,r.tick,r.color,r.secondary,blueprint,
                {r.scale[0],r.scale[1],r.scale[2]},r.animated);
        };
        Check(!create(nullptr,0) && !create(&bp,0) && !probes);
        bp.mCastShadow=sample.castShadow;
        for (U i=0;i<sample.levels;++i) {
            GenerateModel(i);
            models[i]=RScmResource::Create(Paths[i],gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
            auto& level=bp.mLODs.emplace_back();
            level.mMeshName=Paths[i];
            level.mLODCutoff=sample.Cutoff(i);
        }
        missing=true;
        Check(!create(&bp,0));
        missing=false;
        std::unique_ptr<draw::MeshInstance> actors[5];
        for (U i=0;i<5;++i) {
            actors[i]=create(&bp,i);
            Check(actors[i] && actors[i]->entry.Attached());
            auto& actor=*actors[i];
            auto& m=actor.model;
            Check(m.body && m.manipulators.size()==1);
            const auto& scale=m.body->axes;
            auto expected=models[0]->Size()*std::max({scale.x,scale.y,scale.z})*.5f;
            Check(actor.Bounds().radius==expected);
            Check(m.pose.mMesh==(m.Animated()?models[0]:nullptr));
            Check(m.palette.size()==(m.Animated()?actor.Resource()->MaxBones():1));
            for (auto& matrix:m.palette) {
                SkinMatrix zero{};
                Check(!std::memcmp(&matrix,&zero,sizeof matrix));
            }
            Trace(m.tick,m.body->primaryColor,m.body->secondaryColor,&m.body->axes,m.castShadow,
                  m.Animated(),m.body->poseDirty,U(m.pose.mBoneCount),Bits(m.pose.mScale),
                  Bits(actor.Order()),m.manipulators.mStart);
            std::printf("%u/%u ",U(renderer.Meshes().Size()),U(actor.Resource().use_count()));
        }
        missing=true;
        Check(!create(&bp,0));
        Check(!renderer.Empty());
        std::printf(" %u/%u/%u",probes,loads,U(models[0].use_count()));
        for (U i:{2u,1u,3u,0u,4u}) {
            if (i<3) {
                actors[i]->Detach();
                actors[i]->entry.Detach();
                Check(!actors[i]->entry.Attached());
            }
            actors[i].reset();
            std::printf(" %u",U(renderer.Meshes().Size()));
        }
        Check(renderer.Empty());
        for (U i=0;i<sample.levels;++i) Check(models[i].use_count()==1);
    }
};
} // namespace meshactor

int main(int argc,char** argv) { return meshactor::Run<meshactor::Native>(argc,argv); }
