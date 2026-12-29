#include "PlacementOverlay.h"
#include "BatchCache.h"
#include "Camera.h"
#include "CommandGhost.h"
#include "DrawCull.h"
#include "MeshInstance.h"
#include "PlacementCache.h"
#include "STIMap.h"
#include "PrimBatcher.h"
#include "ResourceManager.h"
#include "SceneRender.h"
#include "SelectionBox.h"
#include "ShaderPrograms.h"
#include "TerrainView.h"
#include "UIBuildDragger.h"
#include "UnitBlueprint.h"
#include "UnitDraw.h"
#include "UnitOverlay.h"
#include "UserWorldInput.h"
#include <optional>
#include <tuple>
#include <map>

namespace Moho::draw {
namespace {
gpg::Vector4 Color(unsigned argb) {
    return {((argb>>16)&255)/255.f,((argb>>8)&255)/255.f,(argb&255)/255.f,(argb>>24)/255.f};
}

struct Batch final : BuildOrderTarget {
    UnitOverlay& overlay;
    PrimBatcher& batch;
    bool good=true;
    explicit Batch(UnitOverlay& o) : overlay(o),batch(o.Primitives()) {}
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* technique) override {
        batch.Select(technique);
        good=batch.Programs().Program()>=0;
    }
    void White() override { batch.SetTexture(overlay.Textures().Solid(0xffffffffu)); }
};
} // namespace

struct PlacementOverlay::Graphics final : MeshRenderer::Owner {
    gpg::gal::Renderer& renderer;
    ShaderPrograms& shaders;
    UnitOverlay& overlay;
    UnitLighting lighting;
    MeshRenderer actors;
    CommandGhostResources resources;
    std::optional<PlacementCache> cache;
    std::optional<BuildPreview> preview;
    std::vector<BuildGhost> ghosts;
    const UserWorldInput* input=nullptr;
    WorldCursor cursor;
    WorldOrderEvent event;
    std::optional<Camera> pendingCamera;
    bool shift=false;
    unsigned stamp=0,draws=0,tiles=0;
    struct Group {
        UnitDraw batch;
        UnitColors tint;
        std::optional<RMeshMaterialBlueprint> surface;
        std::vector<const UserMesh*> instances;
    };
    // Two sites of the same type can have different validity colors.
    using Key=std::tuple<const RMeshBlueprint*,int,unsigned,unsigned,bool>;
    std::map<Key,Group> groups;
    std::vector<Group*> order;

    Graphics(gpg::gal::Renderer& r,ShaderPrograms& s,ID3DDeviceResources& d,UnitOverlay& o)
        : renderer(r),shaders(s),overlay(o),resources{ResourceManager::Get(),actors,d,s} {
        Attach(MeshRenderer::Get());
    }

    // Placement owns batches outside the main unit queue. Their default-pool
    // streams must be released even while a ghost is waiting under the mouse.
    void ResetStreams(bool release) override {
        actors.Reset(release);
        for (auto& entry:groups) entry.second.batch.ResetStreams(release);
    }

    void Reset() {
        pendingCamera.reset();
        preview.reset();
        ghosts.clear();
        draws=tiles=0;
        order.clear();
        for (auto& item:groups) item.second.instances.clear();
    }

    bool PrepareModels(const Camera& camera) {
        order.clear();
        for (auto& item:groups) item.second.instances.clear();
        auto bind=[&](const std::shared_ptr<MeshInstance>& instance,bool queued) {
            if (!instance) return;
            const auto& mesh=*instance->Resource();
            auto* bp=mesh.Blueprint();
            if (!bp || mesh.Levels().empty() || !Visible(camera.world,instance->Bounds().box)) return;
            auto& model=instance->model;
            model.tick=stamp;
            model.fraction=1;
            if (!model.SelectGeometry(*bp,mesh.Levels().front()->geometry,0,resources.host,camera))
                return;
            auto& body=*model.body;
            auto [it,inserted]=groups.try_emplace(Key{bp,model.lodIndex,body.primaryColor,
                                                     body.secondaryColor,queued});
            auto& group=it->second;
            if (inserted) {
                if (queued) group.surface=CommandGhostStyle(*bp);
                group.tint={Color(body.primaryColor),Color(body.secondaryColor)};
            }
            if (group.instances.empty()) order.push_back(&group);
            group.instances.push_back(&model);
        };
        for (const auto& item:cache->queued.entries) bind(item.second,true);
        if (!cache->waiting)
            for (const auto& model:cache->models.items) bind(model,false);
        for (auto it=groups.begin();it!=groups.end();) {
            if (it->second.instances.empty()) it=groups.erase(it);
            else ++it;
        }
        for (auto* group:order) {
            auto* material=group->surface?&*group->surface:nullptr;
            if (!group->batch.Prepare(renderer,shaders,resources.textures,lighting,
                                      group->instances,0,material)) return false;
        }
        return true;
    }

    bool Place(const Camera& camera) {
        auto& services=input->Services();
        const bool templated=services.buildTemplate && !services.buildTemplate->mTemplate.empty();
        auto collect=[&](const UIBuildDragger& drag) {
            cache->Place(event,drag,*preview,resources,stamp,templated,ghosts);
        };
        if (auto* drag=input->BuildDrag()) collect(*drag);
        else {
            UIBuildDragger hover(input->Orders(),input->View(),services);
            hover.mStart=hover.mEnd=cursor.position;
            hover.mCamera=&camera;
            if (camera.size.x>0 && camera.size.x<0x1p32f) hover.mDisplayWidth=unsigned(camera.size.x);
            collect(hover);
        }
        return PrepareModels(camera);
    }
};

PlacementOverlay::PlacementOverlay(gpg::gal::Renderer& renderer,ShaderPrograms& shaders,
                                   ID3DDeviceResources& resources,UnitOverlay& overlay)
    : graphics(std::make_unique<Graphics>(renderer,shaders,resources,overlay)) {}
PlacementOverlay::~PlacementOverlay()=default;
bool PlacementOverlay::LoadLighting(const std::string& mapDirectory) {
    graphics->Reset();
    graphics->groups.clear();
    graphics->cache.reset();
    return graphics->lighting.Load(graphics->resources.textures,mapDirectory);
}

void PlacementOverlay::SetShiftDown(bool down) { graphics->shift=down; }

bool PlacementOverlay::Prepare(const UserWorldInput& input,UserOrderContext& orders,UserWorldView& view,
                              WorldOrderServices& services,const WorldCursor& cursor,const Camera& camera) {
    auto& g=*graphics;
    g.Reset();
    if (!orders.rules || !services.map) {
        g.groups.clear();
        g.cache.reset();
        return true;
    }
    if (!g.cache || &g.cache->orders!=&orders) {
        g.cache.reset();
        g.actors.Tree().Resize(services.map->Width(),services.map->Height());
        g.cache.emplace(orders);
    }
    g.input=&input;
    g.cursor=cursor;
    g.event=cursor.valid && orders.view.lua ? view.PrimaryEvent(cursor,0):WorldOrderEvent(cursor,0);
    g.preview.emplace(orders,view,services);
    g.stamp=orders.view.frames?unsigned(orders.view.frames->tick):g.stamp+1;
    if (g.cache->Begin(g.event,g.resources,g.stamp)) {
        if (g.cache->Fetch(g.resources.host)) return g.Place(camera);
        g.pendingCamera=camera;
    }
    return g.PrepareModels(camera);
}

bool PlacementOverlay::Ready() const {
    auto& g=*graphics;
    // A host capturing one frame can poll completion without issuing a
    // second Prepare. Normal viewport updates revisit the tickets each frame.
    if (g.pendingCamera) {
        if (!g.cache->Fetch(g.resources.host) || !g.Place(*g.pendingCamera)) return false;
        g.pendingCamera.reset();
    }
    for (auto* group:g.order) if (!group->batch.Ready()) return false;
    return true;
}

bool PlacementOverlay::Draw(const Camera& camera,const TerrainTargets& targets) {
    auto& g=*graphics;
    g.tiles=g.draws=0;
    if (!g.cache || !g.preview) return true;
    auto graph=g.input->ActiveGraph();
    g.cache->SetGraphOpen(bool(graph));
    UnitInputs textures{targets.shadow,targets.shadowDepth,targets.fogIntel,false};
    for (bool blend:{false,true}) {
        for (auto* group:g.order) {
            if (!group->instances.front()->body->shown) continue;
            group->tint.Apply(g.shaders);
            if (!group->batch.Draw(g.renderer,g.shaders,textures,blend,g.draws)) return false;
        }
    }
    // The preview model is prepared at 0xc203d0. Its cursor tiles belong
    // to the viewport indicator pass at 0xc20551, gated by ren_Ui.
    if (!SceneRenderSettings::ui || !g.cursor.valid || g.cache->waiting) return true;
    auto event=g.input->View().PrimaryEvent(g.cursor,0);
    Batch batch(g.overlay);
    auto& visible=g.input->selection.visibleEntities;
    g.tiles=g.preview->DrawCursor(batch,camera,event,g.ghosts,
        visible?visible():std::vector<UserEntity*>{},g.cache->mesh->mIconFadeInZoom,g.shift);
    return batch.good;
}

bool PlacementOverlay::DrawBox(const UserWorldInput& input,const Camera& camera) {
    auto* drag=input.SelectionDrag();
    if (!drag || !drag->Dragging()) return true;
    auto w=camera.size.x,h=camera.size.y;
    if (!(w>0 && h>0)) return false;
    auto& batch=graphics->overlay.Primitives();
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    if (batch.Programs().Program()<0) return false;
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-(1+2*camera.origin.x)/w,1+(1+2*camera.origin.y)/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    DrawSelectionBox(batch,*drag);
    batch.Flush();
    return true;
}

const std::vector<BuildGhost>& PlacementOverlay::Ghosts() const { return graphics->ghosts; }
unsigned PlacementOverlay::Tiles() const { return graphics->tiles; }
unsigned PlacementOverlay::ModelDraws() const { return graphics->draws; }
} // namespace Moho::draw
