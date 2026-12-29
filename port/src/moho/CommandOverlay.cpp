#include "CommandOverlay.h"
#include "BatchCache.h"
#include "CommandGhost.h"
#include "CommandGraphTarget.h"
#include "CommandStyles.h"
#include "DrawCull.h"
#include "MeshInstance.h"
#include "PrimBatcher.h"
#include "ShaderPrograms.h"
#include "STIMap.h"
#include "TerrainView.h"
#include "UnitDraw.h"
#include "UnitOverlay.h"
#include "UserWorldInput.h"
#include <map>

namespace Moho::draw {
namespace {
struct Submission final : CommandGraphTarget {
    UnitOverlay& overlay;
    PrimBatcher& batch;
    bool good=true;
    unsigned labels=0;
    explicit Submission(UnitOverlay& hud) : overlay(hud),batch(hud.Primitives()) {}
    PrimitiveBatch& Queue() override { return batch; }
    IGlyphRenderer& Glyphs() override { return batch; }
    void Select(const char* name) override {
        batch.Select(name);
        if (batch.Programs().Program()<0) good=false;
    }
    void Sheet(const GraphLines::Texture& texture) override { batch.SetSheet(texture); }
    void White() override { batch.SetTexture(overlay.Textures().Solid(~0u)); }
    void Text(CD3DFont& font,const CommandLabel& label) override {
        ++labels;
        CommandGraphTarget::Text(font,label);
    }
};
gpg::Vector4 Color(unsigned argb) {
    return {float((argb>>16)&255)/255,float((argb>>8)&255)/255,float(argb&255)/255,float(argb>>24)/255};
}
} // namespace

struct CommandOverlay::Graphics final : MeshRenderer::Owner {
    UserWorldInput& input;
    gpg::gal::Renderer& renderer;
    ShaderPrograms& shaders;
    UnitOverlay& hud;
    MeshRenderer actors;
    CommandGhostResources resources;
    UnitLighting lighting;
    unsigned tick=0,hoveredId=~0u,draws=0,labels=0;
    float fraction=0;
    bool visible=false,sized=false;

    struct Group {
        RMeshMaterialBlueprint surface;
        UnitColors colors;
        UnitDraw batch;
        std::vector<const UserMesh*> instances;
    };
    std::map<std::pair<const RMeshBlueprint*,int>,Group> groups;
    std::vector<Group*> order;

    Graphics(UserWorldInput& input,gpg::gal::Renderer& renderer,ShaderPrograms& shaders,
             ID3DDeviceResources& textures,UnitOverlay& hud)
        : input(input),renderer(renderer),shaders(shaders),hud(hud),
          resources{ResourceManager::Get(),actors,textures,shaders} {
        Attach(MeshRenderer::Get());
    }

    // Queued orders live outside the normal unit batches. Release their
    // dynamic buffers on device loss, keeping the graph for the next draw.
    void ResetStreams(bool release) override {
        actors.Reset(release);
        for (auto& group:groups) group.second.batch.ResetStreams(release);
    }

    bool PrepareModels(const Camera& camera,UICommandGraph& graph) {
        for (auto& [key,group]:groups) group.instances.clear();
        for (auto& [key,node]:graph.Waypoints()) {
            if (!node.ghost || !node.command.Get()) continue;
            auto& actor=*node.ghost;
            auto& model=actor.model;
            const auto& mesh=*actor.Resource();
            auto* blueprint=mesh.Blueprint();
            if (!blueprint || mesh.Levels().empty() || !Visible(camera.world,actor.Bounds().box)) continue;
            model.tick=tick;
            model.fraction=fraction;
            if (!model.SelectGeometry(*blueprint,mesh.Levels().front()->geometry,0,resources.host,camera))
                continue;
            auto [it,inserted]=groups.try_emplace({blueprint,model.lodIndex});
            auto& group=it->second;
            if (inserted) {
                group.surface=CommandGhostStyle(*blueprint);
                group.colors={Color(model.body->primaryColor),Color(model.body->secondaryColor)};
            }
            if (group.instances.empty()) order.push_back(&group);
            group.instances.push_back(&model);
        }
        for (auto it=groups.begin();it!=groups.end();) {
            if (it->second.instances.empty()) it=groups.erase(it);
            else ++it;
        }
        for (auto* group:order)
            if (!group->batch.Prepare(renderer,shaders,resources.textures,lighting,group->instances,
                                      0,&group->surface)) return false;
        return true;
    }
};

CommandOverlay::CommandOverlay(UserWorldInput& input,gpg::gal::Renderer& renderer,ShaderPrograms& shaders,
                               ID3DDeviceResources& textures,UnitOverlay& hud)
    : graphics(std::make_unique<Graphics>(input,renderer,shaders,textures,hud)) {}

CommandOverlay::~CommandOverlay() {
    graphics->input.CancelEdit();
    graphics->input.CloseGraph();
}

bool CommandOverlay::LoadLighting(const std::string& mapDirectory) {
    return graphics->lighting.Load(graphics->resources.textures,mapDirectory);
}

bool CommandOverlay::Prepare(const Camera& camera,const OrderVisibility& state,bool shift,unsigned tick,
                             float fraction,unsigned hoveredId) {
    auto& g=*graphics;
    g.order.clear();
    g.labels=g.draws=0;
    g.tick=tick;
    g.fraction=fraction;
    g.hoveredId=hoveredId;
    g.visible=state.ShowsOrders(shift);
    auto held=g.input.ActiveGraph();
    if (held) {
        held->scene=g.input.selection.scene;
        held->Update(tick,hoveredId,&g.resources);
    }
    if (!g.visible) {
        g.input.CloseGraph();
        g.groups.clear();
        return true;
    }
    if (!g.sized && g.input.Services().map) {
        auto& map=*g.input.Services().map;
        g.actors.Tree().Resize(map.Width(),map.Height());
        g.sized=true;
    }
    auto textures=CommandTextures::From(g.resources.textures,g.hud.Textures());
    auto graph=g.input.OpenGraph(textures,tick,hoveredId,&g.resources);
    return g.PrepareModels(camera,*graph);
}

bool CommandOverlay::Ready() const {
    for (auto* group:graphics->order) if (!group->batch.Ready()) return false;
    return true;
}

bool CommandOverlay::DrawModels(const TerrainTargets& targets) {
    auto& g=*graphics;
    g.draws=0;
    UnitInputs inputs{targets.shadow,targets.shadowDepth,targets.fogIntel,false};
    for (auto* group:g.order) {
        group->colors.Apply(g.shaders);
        if (!group->batch.DrawAll(g.renderer,g.shaders,inputs,g.draws)) return false;
    }
    return true;
}

bool CommandOverlay::Draw(const Camera& camera) {
    auto& g=*graphics;
    if (!g.visible) return true;
    auto graph=g.input.ActiveGraph();
    if (!graph) return false;
    Submission target(g.hud);
    graph->Draw(target,camera,int(g.tick),g.fraction,g.tick,g.hoveredId);
    g.labels=target.labels;
    auto* map=g.input.Services().map;
    return target.good && (!map || g.hud.DrawBuildOrders(camera,g.input.Orders(),*map));
}
unsigned CommandOverlay::ModelDraws() const { return graphics->draws; }
unsigned CommandOverlay::Labels() const { return graphics->labels; }
} // namespace Moho::draw
