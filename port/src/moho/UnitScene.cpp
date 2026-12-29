#include "UnitScene.h"
#include "STIMap.h"
#include "ShaderPrograms.h"

namespace Moho::draw {

UnitScene::UnitScene(gpg::gal::Renderer& render,ShaderPrograms& library,ID3DDeviceResources& device,
                     const STIMap& terrain)
    : renderer(render),shaders(library),resources(device),map(terrain),
      models(map.Width(),map.Height()) {}

void UnitScene::StreamOwner::ResetStreams(bool release) {
    for (auto& pair:scene.groups) pair.second.batch.ResetStreams(release);
    scene.order.clear();
    scene.queue.groups.clear();
    scene.good=false;
}

bool UnitScene::LoadLighting(const std::string& mapDirectory) {
    order.clear();
    groups.clear();
    queue.groups.clear();
    models.Clear();
    good=false;
    return lighting.Load(resources,mapDirectory);
}

const UserMesh* UnitScene::Find(unsigned id) const {
    return models.Find(id);
}

bool UnitScene::Update(UserFrameReceiver& receiver,ResourceFactoryHost& host,const Camera& camera,
                       float fraction,const UserMeshOptions& options,const TerrainLights* lights) {
    return PrepareBatches(receiver,host,camera,fraction,options,lights,0,map.WaterElevation());
}

bool UnitScene::Update(UserFrameReceiver& receiver,ResourceFactoryHost& host,const Camera& camera,
                       float fraction,const UserMeshOptions& options,const TerrainLights* lights,
                       const std::vector<UnitQueue::Object>& extra) {
    return PrepareBatches(receiver,host,camera,fraction,options,lights,0,map.WaterElevation(),&extra);
}

bool UnitScene::UpdateReflection(UserFrameReceiver& receiver,ResourceFactoryHost& host,
                                 const Camera& main,const Camera& reflected,float fraction,
                                 float elevation,const UserMeshOptions& options) {
    Camera query=main;
    query.world=reflected.world;
    return PrepareBatches(receiver,host,query,fraction,options,nullptr,2,elevation);
}

bool UnitScene::PrepareBatches(UserFrameReceiver& receiver,ResourceFactoryHost& host,
                               const Camera& camera,float fraction,const UserMeshOptions& options,
                               const TerrainLights* lights,unsigned pass,float elevation,
                               const std::vector<UnitQueue::Object>* extra) {
    stats={};
    waterVisible=false;
    good=false;
    order.clear();
    for (auto& [key,group]:groups) group.visible=false;

    // The model tree includes ornaments and static geometry. The selectable
    // entity tree uses different bounds. Sample geometry only for this view.
    models.Prepare(receiver,host,camera,fraction,options);
    auto& meshes=MeshRenderer::Get();
    streamOwner.Attach(meshes);
    auto& pending=meshes.passes[pass];
    if (extra && !extra->empty()) {
        auto combined=models.Visible();
        combined.insert(combined.end(),extra->begin(),extra->end());
        queue.Build(combined,pass,elevation,lights,pending);
    } else queue.Build(models.Visible(),pass,elevation,lights,pending);
    for (const auto& entry:queue.groups) {
        const auto& key=entry.key;
        if (pass==2 && !(key.water&2)) continue;
        auto& group=groups[key];
        group.visible=true;
        const auto& body=entry.models.front()->body;
        auto* bp=body?body->blueprint:nullptr;
        group.flags.Set(bp!=nullptr,bp && bp->mDrawAfterWater,bp && bp->mClippedByWater,key.water);
        group.colors={UnitTeamColor(key.primaryColor),UnitTeamColor(key.secondaryColor)};
        if (!group.batch.Prepare(renderer,shaders,resources,lighting,entry.models,key.lights)) return false;
        order.push_back(&group);
        stats.models+=unsigned(entry.models.size());
    }
    for (auto it=groups.begin();it!=groups.end();) {
        if (!it->second.visible) it=groups.erase(it);
        else ++it;
    }
    stats.groups=unsigned(order.size());
    good=true;
    return true;
}

std::vector<std::shared_ptr<ID3DTextureSheet>> UnitScene::PendingTextures() const {
    // Return owning references. Pumping the loading UI can reset the
    // display device, which invalidates the live batch order.
    std::vector<std::shared_ptr<ID3DTextureSheet>> textures;
    for (auto* group:order) group->batch.PendingTextures(textures);
    return textures;
}

bool UnitScene::Ready() const {
    bool ready=good;
    for (auto* group:order) if (!group->batch.Ready()) ready=false;
    return ready;
}

struct UnitScene::Submission {
    UnitScene& view;
    const Camera& camera;
    const UnitInputs& inputs;
    unsigned& count;

    void Begin(bool) { view.shaders.SetViewProjection(camera.matrices.viewProjection); }
    void Clip(bool enable) {
        view.renderer.GetPipelineState()->SetClipPlane(0,enable,nullptr,nullptr,nullptr);
    }
    void Colors(const Group& group) { group.colors.Apply(view.shaders); }
    bool Submit(Group& group,bool) {
        return group.batch.DrawAll(view.renderer,view.shaders,inputs,count);
    }
};

void UnitScene::Submit(const Camera& camera,const UnitInputs& inputs,
                       const UnitSubmission& pass,unsigned& count) {
    if (!good) return;
    Submission commands{*this,camera,inputs,count};
    good=pass.Draw(order,commands);
}

void UnitScene::Depth(const Camera& camera,gpg::gal::RenderTarget* fog,bool water,unsigned mask) {
    waterVisible=water;
    if (waterVisible) {
        // Plane zero clips the main scene at the surface. The mirrored
        // camera has its own plane at the map's optional reflection level.
        D3DXVECTOR3 point(0,map.WaterElevation(),0),normal(0,1,0);
        D3DXMATRIX vp(&camera.matrices.viewProjection.row[0][0]);
        renderer.GetPipelineState()->SetClipPlane(0,false,&point,&normal,&vp);
    }
    Submit(camera,{nullptr,nullptr,fog,true},{true,waterVisible,3,mask},stats.depth);
}

void UnitScene::DrawLayer(const Camera& camera,const TerrainTargets& t,
                          bool water,unsigned layers,unsigned mask) {
    Submit(camera,{t.shadow,t.shadowDepth,t.fogIntel,false},{false,water,layers,mask},
           layers==1?stats.opaque:stats.blended);
}
void UnitScene::Opaque(const Camera& camera,const TerrainTargets& t) {
    DrawLayer(camera,t,waterVisible,1,3);
}

void UnitScene::Blended(const Camera& camera,const TerrainTargets& t) {
    DrawLayer(camera,t,waterVisible,2,3);
}

void UnitScene::Reflected(const Camera& camera,const TerrainTargets& t,unsigned layers,unsigned waterMask) {
    Submit(camera,{t.shadow,t.shadowDepth,nullptr,false},{false,false,layers,waterMask},stats.opaque);
}
} // namespace Moho::draw