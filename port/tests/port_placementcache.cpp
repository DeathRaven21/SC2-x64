#include "placementcache_fixture.h"
#include "../src/moho/CommandGhost.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/PlacementCache.h"
#include "../src/moho/UIBuildDragger.h"
#include "../src/moho/STIMap.h"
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
    Ref LoadDeferredTexture(const char* path,ResourceWatcher*,bool fallback) override {
        Check(!std::strcmp(path,Case{}.Normal()) && fallback);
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
    RUnitBlueprint* alternate=nullptr;
    RUnitBlueprint* FindUnit(const RResId&) override { return alternate; }
    RMeshBlueprint mesh{"preview",this};
};
struct Native final : ResourceFactoryHost {
    std::shared_ptr<RScmResource> model;
    bool ready=false,fetching=false;
    U requests=0,loads=0;
    struct Ticket : DeferredResource {
        bool* ready;
        bool IsReady() const override { return *ready; }
        const char* GetName() const override { return ""; }
    };
    std::shared_ptr<DeferredResource> Request(const char* name,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>());
        Check(!std::strcmp(name,"/model.scm") || !std::strcmp(name,"/lower.scm"));
        ++requests;
        auto result=std::make_shared<Ticket>();
        result->ready=&ready;
        return result;
    }
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>());
        if (fetching) ++loads;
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
    PlacementPlan p;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    RUnitBlueprint unit{"unit",&rules},alt{"alt",&rules};
    UserUnit builder;
    UserCommand* commands[3]{};
    draw::MeshRenderer renderer;
    CD3DDevice& device=CD3DDevice::Get();
    CommandGhostResources resources{*this,renderer,*device.GetResources(),
        *static_cast<Shaders*>(device.GetShaders())};
    std::optional<draw::PlacementCache> cache;
    void Cursor(bool other,U i,bool append) {
        if (!p.mesh) return;
        if (append) cache->Append(resources,p.tick+i,other?alt:unit);
        else cache->Replace(resources,p.tick+i+10,i,other?alt:unit);
    }
    void Graph(bool open) { cache->SetGraphOpen(open); }
    void Clear() { cache->Clear(); }
    void Step(U pass) {
        for (U i=0;i<3;++i) {
            auto& v=commands[i]->mVariable;
            v.mType=EUnitCommandType(p.Type(i,pass));
            v.mTarget.mType=STITARGET_Position;
            float point[3]{};
            p.Point(point,i,pass);
            std::memcpy(&v.mTarget.mPosition,point,12);
        }
        auto tick=p.tick+20+pass;
        cache->UpdateQueued(resources,tick);
        for (auto& [key,actor]:cache->queued.entries) {
            if (actor->model.tick!=tick) continue;
            auto& level=*actor->Resource()->Levels().front();
            const auto& m=*level.materials.front().front();
            Material(m.file.c_str(),m.technique.c_str(),m.state.c_str(),m.mode,m.setOrdinal);
            for (auto& d:m.defines) std::printf(" %s=%s",d.first.c_str(),d.second.c_str());
            for (auto& s:m.samplers) std::printf(" [%s]",s.c_str());
            for (auto& ref:m.textures) std::printf("%d",int(bool(ref)));
        }
    }
    static void Show(const draw::MeshInstance& a) {
        Check(a.entry.Attached());
        const auto& body=*a.model.body;
        Actor(a.model.tick,&body.axes.x,body.primaryColor,body.secondaryColor);
    }
    void Trace() {
        auto& models=cache->models.items;
        Check(models.size()==cache->types.size());
        std::printf(" [%u,%u,%u]",U(models.size()),U(cache->queued.entries.size()),U(cache->graphOpen));
        for (U i=0;i<models.size();++i) {
            std::printf(" %u",cache->types[i]==&alt);
            Show(*models[i]);
        }
        for (auto& [key,actor]:cache->queued.entries) {
            Show(*actor);
            const auto& m=actor->model;
            Check(m.body->motion->SameEndpoints(m.transform,m.transform));
            Stamp(key,&m.transform.position.x,!m.body->shown);
        }
    }
    void Prepare() {
        for (auto* c:commands) c->mVariable.mType=UNITCOMMAND_Move;
        U width=2+trial%3,height=2+trial%4;
        unit.mFootprint={std::uint8_t(width),std::uint8_t(height),std::uint8_t(trial%2?1:2),0,0,-50,50};
        unit.mPhysics.mSkirtSizeX=float(width);
        unit.mPhysics.mSkirtSizeZ=float(height);
        unit.mPhysics.mBuildOnLayerCaps=ELayer(trial%2?2:0);
        unit.mGeneral.mFactionName=trial%2?"UEF":"Illuminate";
        alt.mGeneral.mFactionName=trial%2?"Illuminate":"UEF";
        rules.alternate=&alt;
        auto& lower=rules.mesh.mLODs.emplace_back();
        if (p.Second()) lower.mMeshName="/lower.scm";
        STIMap map(32,32);
        map.SetWater(p.Water(),4);
        map.SetPlayableArea({0,0,32,32});
        WorldOrderServices services;
        services.map=&map;
        services.checkPlacement=p.CheckSites();
        BuildTemplate placement;
        placement.mWidth=4;
        placement.mHeight=2;
        placement.Add({{.25f,0,0},0,"alt"});
        UserWorldView world(orders);
        UIBuildDragger drag(orders,world,services);
        draw::BuildPreview preview(orders,world,services);
        std::vector<draw::BuildGhost> sites;
        for (U step=0;step<7;++step) {
            ready=!p.Delay(step);
            WorldOrderEvent event;
            event.kind=WorldOrderEvent::Kind(p.Mode(step));
            event.blueprint=event.kind?&unit:nullptr;
            services.buildTemplate=p.Template(step)?&placement:nullptr;
            float a[3],b[3],hover[3];
            p.Drag(step,a,b,hover);
            std::memcpy(&drag.mStart,a,12);
            std::memcpy(&drag.mEnd,b,12);
            std::memcpy(&event.position,hover,12);
            unsigned tick=p.tick+40+step;
            if (cache->Begin(event,resources,tick)) {
                fetching=true;
                bool done=cache->Fetch(*this);
                fetching=false;
                if (done) cache->Place(event,drag,preview,resources,tick,p.Template(step),sites);
            }
            std::printf(" m%u.%u.%u.%u.%u.%u.%u",U(cache->mode),U(cache->waiting),U(cache->state),
                        U(cache->pending.mHandles.size()),U(cache->retained.items.size()),requests,loads);
            Trace();
            for (auto& model:cache->models.items) Position(&model->model.transform.position);
        }
    }
    void Test() {
        model=RScmResource::Create("/model.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(model));
        auto& lod=rules.mesh.mLODs.emplace_back();
        lod.mMeshName="/model.scm";
        auto& set=lod.mMaterialSets.emplace_back();
        set.mMaterials.emplace_back().mNormalName=p.Normal();
        unit.mDisplay.mUniformScale=p.Scale(false);
        alt.mDisplay.mUniformScale=p.Scale(true);
        renderer.Tree().Resize(128,128);
        orders.rules=&rules;
        cache.emplace(orders);
        Check(!cache->mesh && !cache->mode && !cache->waiting && !cache->graphOpen &&
              cache->state==draw::PlacementState::Valid);
        Words(&cache->start,12);
        Words(&cache->end,12);
        for (U i=0;i<3;++i) {
            SSTICommandConstantData data;
            data.mId=int(p.Key(i));
            if (p.blueprint || i!=1) data.mBlueprint=i%2?&alt:&unit;
            commands[i]=&db.Create(data,false,1);
        }
        builder.mId={34};
        builder.mUnitVariable.mUnknown20=p.building?1u<<5:0;
        builder.mUnitVariable.mUnknown2C[3]=p.progress;
        builder.mQueue=std::make_unique<UserCommandQueue>(builder,db);
        gpg::fastvector_n<int,3> ids;
        ids.resize(3,0);
        ids[0]=0x1ffffff;ids[1]=int(p.front);ids[2]=42;
        builder.mQueue->Apply(ids);
        if (p.assigned) commands[1]->AddUnit(1,builder);
        p.Script(*this);
        cache.reset();
        Check(renderer.Empty() && !renderer.Meshes().Size());
    }
};
} // namespace commandghost
int main(int argc,char** argv) { return meshbind::Run<commandghost::Native>(argc,argv); }
