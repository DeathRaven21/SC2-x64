#include "commandghost_fixture.h"
#include "../src/moho/CommandGhost.h"
#include "../src/moho/MeshInstance.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ShaderPrograms.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"

namespace commandghost {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Resources final : D3DDeviceServices {
    using Ref=std::shared_ptr<ID3DTextureSheet>;
    void RestoreResources(bool) override { std::abort(); }
    void LoseResources() override { std::abort(); }
    void ShutdownResources() override { std::abort(); }
    void ResetCache() override { std::abort(); }
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { std::abort(); }
    Ref CreateTexture(U,U,U,bool) override { std::abort(); }
    Ref LoadTexture(const char*,ResourceWatcher*,bool) override { return {}; }
    Ref LoadDeferredTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        Check(!std::strcmp(path,Case{}.Normal()) && !watcher && fallback);
        return std::make_shared<Sheet>();
    }
};
struct Shaders final : ShaderPrograms {
    bool Compile(Variant&,bool) override { std::abort(); }
    void Activate(Variant&) override { std::abort(); }
    void Load() override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RMeshBlueprint* FindMesh(const RResId&) override { return Case{}.mesh?&mesh:nullptr; }
    RMeshBlueprint mesh{"preview",this};
};
struct Native final : ResourceFactoryHost {
    std::shared_ptr<RScmResource> model;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>());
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
    void Test() {
        Case p;
        model=RScmResource::Create("/model.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(model));
        Rules rules;
        auto& lod=rules.mesh.mLODs.emplace_back();
        lod.mMeshName="/model.scm";
        auto& set=lod.mMaterialSets.emplace_back();
        set.mMaterials.emplace_back().mNormalName=p.Normal();
        RUnitBlueprint unit("unit",&rules);
        unit.mDisplay.mUniformScale=p.scale;
        SSTICommandConstantData data;
        data.mId=42;
        data.mBlueprint=p.blueprint?&unit:nullptr;
        UserCommand cmd(data,false,1);
        cmd.SetType(2,EUnitCommandType(p.type));
        UserCommandTarget t;
        t.type=STITARGET_Position;
        std::memcpy(&t.position,p.target,12);
        cmd.SetTarget(2,t);
        auto& device=CD3DDevice::Get();
        draw::MeshRenderer renderer;
        renderer.Tree().Resize(128,128);
        CommandGhostResources resources{*this,renderer,*device.GetResources(),
            *static_cast<Shaders*>(device.GetShaders())};
        CommandWaypoint node;
        if (p.live) node.command.Set(&cmd);
        std::memcpy(&node.position,p.initial,12);
        node.weight=p.weight;
        CreateCommandGhost(node,rules,resources,p.tick);
        auto* actor=node.ghost.get();
        CreateCommandGhost(node,rules,resources,p.tick);
        Check(node.ghost.get()==actor);
        if (actor) {
            Check(actor->entry.Attached());
            auto& level=*actor->Resource()->Levels().front();
            Check(!level.materials.empty() && !level.materials.front().empty());
            const auto& m=*level.materials.front().front();
            Material(m.file.c_str(),m.technique.c_str(),m.state.c_str(),m.mode,m.setOrdinal);
            for (auto& d:m.defines) std::printf(" %s=%s",d.first.c_str(),d.second.c_str());
            for (auto& s:m.samplers) std::printf(" [%s]",s.c_str());
            for (auto& ref:m.textures) std::printf("%d",int(bool(ref)));
            const auto& body=*actor->model.body;
            Actor(actor->model.tick,&body.axes.x,body.primaryColor,body.secondaryColor);
            Position(&actor->model.transform.position);
        }
        auto move=[&] {
            auto footprint=MoveCommandGhost(node,{},p.tick);
            if (actor && node.command.Get()) {
                const auto& m=actor->model;
                Check(m.body->motion->SameEndpoints(m.transform,m.transform));
                Position(&m.transform.position);
            }
            if (footprint.unit) {
                Check(footprint.unit==&unit && !std::memcmp(&footprint.position,&actor->model.transform.position,12));
                Tile(footprint.color);
            }
        };
        move();
        std::memcpy(&node.position,p.drag,12);
        for (U flags:{0x10001u,1u,0u}) {
            node.dragging=flags&1;
            node.valid=flags&0x10000;
            move();
        }
        node.command.Set(nullptr);
        move();
        node.ghost.reset();
        Check(renderer.Empty() && !renderer.Meshes().Size());
    }
};
} // namespace commandghost
int main(int argc,char** argv) { return meshbind::Run<commandghost::Native>(argc,argv); }
