#include "uifeedback_fixture.h"
#include "../src/moho/CommandFeedback.h"
#include "../src/moho/CommandMarkers.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/GlyphRenderer.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"
extern "C" {
#include <lua.h>
}

namespace uifeedback {
using namespace Moho;

struct Batch : IGlyphRenderer {
    void Flush() { Emit(1000); }
    void Select(const char* name) { std::printf("%s,",name); }
    void SetTransforms(const gpg::Matrix4&,const gpg::Matrix4&) { Emit(1001); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& image) override {
        auto file=std::dynamic_pointer_cast<CD3DFileBatchTexture>(image);
        Check(file && file->Name()=="badge.dds" && file->border==1);
        Emit(1002);
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        for (auto& v:{a,b,c,d}) {
            Emit(Bits(v.position.x));Emit(Bits(v.position.y));Emit(Bits(v.position.z));
            Emit(v.color);Emit(Bits(v.texCoord.u));Emit(Bits(v.texCoord.v));
        }
    }
};
struct Native final : RRuleGameRules, ResourceFactoryHost {
    static void Setup() {
        MainThreadDispatcher().RegisterCurrentThread();
        auto* command=Console::Get().Find("ren_CommandFeedbackTechnique");
        Check(command);
        std::printf("%s %s %s\n",command->Name(),command->Help(),CommandFeedbackTechnique.c_str());
        SCA_RegisterReflection();
        SCM_RegisterReflection();
        BATCHTEXTURE_RegisterReflection();
    }
    static void Done() { AnimControl::ClearBoneCache(); }
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RMeshBlueprint* FindMesh(const RResId& id) override {
        Check(id.mName=="visual");
        return &mesh;
    }
    RPropBlueprint* FindProp(const RResId& id) override {
        Check(id.mName=="prop");
        return &prop;
    }
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher);
        if (type==gpg::RTYPE_Of<RScmResource>()) {
            Check(!std::strcmp(path,"unit.scm"));
            return model;
        }
        if (type==gpg::RTYPE_Of<SBatchTextureData>()) {
            Check(!std::strcmp(path,"badge.dds"));
            auto data=std::make_shared<SBatchTextureData>();
            U pixels[64]{};
            Check(data->Assign(8,8,pixels,32));
            return data;
        }
        Check(type==gpg::RTYPE_Of<RScaResource>() && !std::strcmp(path,"clip.sca"));
        return clip;
    }
    RMeshBlueprint mesh{"visual",this};
    RPropBlueprint prop{"prop",this};
    std::shared_ptr<RScmResource> model;
    std::shared_ptr<RScaResource> clip=std::make_shared<RScaResource>();
    draw::Camera camera;
    draw::CommandMarkers renderer;
    U frame=0;
    CommandFeedback feedback{*this};
    LuaInitGroups groups;
    CommandFeedbackLuaBindings bindings{groups,feedback};
    ScriptState vm;

    explicit Native(U k) {
        Console::Get().Execute(k&1?"ren_CommandFeedbackTechnique Custom":"ren_CommandFeedbackTechnique TSelectionBracket");
        model=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())));
        Check(model && clip->Load("clip.sca",gpg::CopyMemBuffer(scatest::file.data(),U(scatest::file.size()))));
        mesh.mLODs.resize(1);
        auto& level=mesh.mLODs.front();
        level.mMeshName="unit.scm";
        level.mLODCutoff=100000.f;
        level.mMaterialSets.emplace_back().mMaterials.emplace_back();
        camera.SetOrthographic(2048,2048,.5f,4096);
        camera.SetLookAt({0,300,0},{0,0,0},{0,0,-1});
        prop.mDisplay.mMeshBlueprint.Assign("visual");
        feedback.expired=[](const auto& m) { Expired(m.id); };
        groups.user.Apply(vm.Get());
    }
    void Begin(U tick,float scale) {
        feedback.rules=this;
        feedback.tick=tick;
        prop.mDisplay.mUniformScale=scale;
    }
    void Run(const char* source) { Check(!vm.Run(source,"@commands")); }
    void Step(float dt) { feedback.Advance(dt); }
    void Show() {
        // Compare the same actor fields the PC fixture reads. Advance the
        // displayed frame independently of the marker's creation tick.
        unsigned tick=feedback.tick+(++frame)*3;
        renderer.Prepare(feedback,*this,camera,tick,.25f);
        auto actor=renderer.Visible().begin();
        Emit(U(feedback.Markers().size()));
        for (const auto& m:feedback.Markers()) {
            Emit(m.id);
            Emit(Bits(m.age));
            Emit(Bits(m.duration));
            if (!m.mesh) {
                Emit(Bits(m.rotateSpeed));Emit(Bits(m.rotationMax));Emit(Bits(m.angle));
                continue;
            }
            Check(actor!=renderer.Visible().end() && actor->mesh && actor->mesh->body);
            const auto& scene=*actor->mesh;
            ++actor;
            Check(scene.tick==tick && scene.fraction==.25f && scene.resource==m.mesh);
            Check(scene.effect==m.lifetimeTicks && scene.body->stamp==m.createdAt);
            Emit(Bits(scene.effect));
            Emit(scene.body->stamp);
            Emit(Bits(scene.scale));
            Emit(scene.body->animated);
            const auto& p=scene.transform.position;
            Emit(Bits(p.x));Emit(Bits(p.y));Emit(Bits(p.z));
            Emit(m.texture=="image.dds");
            Emit(m.pose!=nullptr);
            if (m.pose) {
                Check(m.pose->mUserAnims.size()==1);
                const auto& a=m.pose->mUserAnims.front();
                Emit(Bits(m.pose->mScale));Emit(Bits(a.mRate));Emit(Bits(a.mStartTick));Emit(U(a.mId));
            }
        }
        Check(actor==renderer.Visible().end());
        Batch batch;
        feedback.Draw(batch,{},{});
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace uifeedback
int main(int argc,char** argv) { return uifeedback::Cases<uifeedback::Native>(argc,argv); }
