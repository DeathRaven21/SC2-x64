#include "PlacementOverlay.h"
#include "BatchCache.h"
#include "Camera.h"
#include "GameRules.h"
#include "PrimBatcher.h"
#include "ResourceManager.h"
#include "ScmFactory.h"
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

struct PlacementOverlay::Graphics {
    gpg::gal::Renderer& renderer;
    ShaderPrograms& shaders;
    ID3DDeviceResources& resources;
    UnitOverlay& overlay;
    UnitLighting lighting;
    const RUnitBlueprint* root=nullptr;
    std::optional<BuildPreview> preview;
    std::vector<BuildGhost> ghosts;
    const UserWorldInput* input=nullptr;
    float fade=0;
    unsigned stamp=0,draws=0,tiles=0;
    struct Group {
        UnitDraw batch;
        UnitColors tint;
        std::vector<const UserMesh*> instances;
    };
    // Color is part of the key. A single drag can cover blocked and
    // available sites even when all instances share a blueprint.
    using Key=std::tuple<const RUnitBlueprint*,int,unsigned>;
    std::map<Key,Group> groups;
    std::vector<Group*> order;
    std::vector<std::unique_ptr<UserMesh>> models;

    Graphics(gpg::gal::Renderer& r,ShaderPrograms& s,ID3DDeviceResources& d,UnitOverlay& o)
        : renderer(r),shaders(s),resources(d),overlay(o) {}

    void Reset() {
        root=nullptr;
        preview.reset();
        ghosts.clear();
        draws=tiles=0;
        order.clear();
        for (auto& item:groups) item.second.instances.clear();
    }

    bool PrepareModels(RRuleGameRules& rules,const Camera& camera) {
        auto& host=ResourceManager::Get();
        ++stamp;
        // This is a render sample only. No entity is inserted in the user's
        // scene and no simulation ID is consumed by a placement ghost.
        UserFrameReceiver::Record pose;
        pose.object=std::make_unique<UserEntity>();
        auto& data=pose.data;
        data.mVisibility=VIZMODE_Always;
        data.mUnknown119=true;
        data.mUnknown11A=true;
        models.resize(ghosts.size());
        for (std::size_t i=0;i<ghosts.size();++i) {
            auto& instance=ghosts[i];
            auto* bp=instance.blueprint;
            auto* display=rules.FindMesh(bp->mDisplay.mMeshBlueprint);
            if (!display || display->mLODs.empty()) continue;
            data.mMesh=display;
            data.mScmResource=GetScmResource(host,display->mLODs.front().mMeshName.c_str());
            if (!data.mScmResource) continue;
            data.mTransform44=data.mTransform28={{1,0,0,0},instance.position};
            pose.pose.SetScale(data,bp);
            if (!models[i]) models[i]=std::make_unique<UserMesh>();
            auto& model=*models[i];
            if (!model.Update(pose,host,camera,stamp,1)) continue;
            auto& group=groups[{bp,model.lodIndex,instance.color}];
            if (group.instances.empty()) {
                auto colored=Color(instance.color),dark=Color(0xff222222);
                group.tint=bp->mGeneral.mFactionName=="Illuminate" ? UnitColors{colored,dark}:
                    UnitColors{dark,colored};                                 // 0xa52378
                order.push_back(&group);
            }
            group.instances.push_back(&model);
        }
        for (auto it=groups.begin();it!=groups.end();) {
            if (it->second.instances.empty()) it=groups.erase(it);
            else ++it;
        }
        for (auto* group:order)
            if (!group->batch.Prepare(renderer,shaders,resources,lighting,group->instances)) return false;
        return true;
    }
};

PlacementOverlay::PlacementOverlay(gpg::gal::Renderer& renderer,ShaderPrograms& shaders,
                                   ID3DDeviceResources& resources,UnitOverlay& overlay)
    : graphics(std::make_unique<Graphics>(renderer,shaders,resources,overlay)) {}
PlacementOverlay::~PlacementOverlay()=default;
bool PlacementOverlay::LoadLighting(const std::string& mapDirectory) {
    graphics->Reset();
    graphics->groups.clear();
    return graphics->lighting.Load(graphics->resources,mapDirectory);
}

bool PlacementOverlay::Prepare(const UserWorldInput& input,UserOrderContext& orders,UserWorldView& view,
                              WorldOrderServices& services,const WorldCursor& cursor,const Camera& camera) {
    auto& g=*graphics;
    g.Reset();
    auto finish=[&] {
        g.groups.clear();
        g.models.clear();
        return true;
    };
    if (!orders.view.lua || !orders.rules || !services.map || !cursor.valid) return finish();
    auto event=view.PrimaryEvent(cursor,0);
    if (event.kind!=WorldOrderEvent::Place && event.kind!=WorldOrderEvent::Build) return finish();
    auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
    if (!bp) return finish();
    auto* mesh=orders.rules->FindMesh(bp->mDisplay.mMeshBlueprint);
    if (!mesh || mesh->mLODs.empty()) return finish();
    g.preview.emplace(orders,view,services);
    g.root=bp;
    g.fade=mesh->mIconFadeInZoom;
    g.input=&input;
    if (auto* drag=input.BuildDrag()) {
        g.preview->Collect(event,*drag,g.ghosts);
    } else {
        UIBuildDragger hover(orders,view,services);
        hover.mStart=hover.mEnd=cursor.position;
        hover.mCamera=&camera;
        if (camera.size.x>0 && camera.size.x<0x1p32f) hover.mDisplayWidth=unsigned(camera.size.x);
        g.preview->Collect(event,hover,g.ghosts);
    }
    return g.PrepareModels(*orders.rules,camera);
}

bool PlacementOverlay::Ready() const {
    for (auto* group:graphics->order) if (!group->batch.Ready()) return false;
    return true;
}

bool PlacementOverlay::Draw(const Camera& camera,const TerrainTargets& targets) {
    auto& g=*graphics;
    g.tiles=g.draws=0;
    if (!g.root) return true;
    UnitInputs textures{targets.shadow,targets.shadowDepth,targets.fogIntel,false};
    for (bool blend:{false,true}) {
        for (auto* group:g.order) {
            group->tint.Apply(g.shaders);
            if (!group->batch.Draw(g.renderer,g.shaders,textures,blend,g.draws)) return false;
        }
    }
    Batch batch(g.overlay);
    auto& visible=g.input->selection.visibleEntities;
    g.tiles=g.preview->Draw(batch,camera,*g.root,g.ghosts,visible?visible():std::vector<UserEntity*>{},g.fade);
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
