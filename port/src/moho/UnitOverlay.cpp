#include "UnitOverlay.h"
#include "BuildOrderOverlay.h"
#include "EconomyOverlayPass.h"
#include "UserOrder.h"
#include "BatchAtlas.h"
#include "BatchCache.h"
#include "BatchFactory.h"
#include "Camera.h"
#include "D3DFont.h"
#include "D3DDevice.h"
#include "D3DDeviceResources.h"
#include "Disk.h"
#include "PrimBatcher.h"
#include "ResourceManager.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "ScmResource.h"
#include "UserFrame.h"

namespace Moho::draw {
namespace {
BatchTextureLoader Loader() {
    BATCHTEXTURE_RegisterReflection();
    return {DISK_ReadFile};
}
} // namespace

struct UnitOverlay::Graphics {
    ResourceManager resources;
    SBatchTextureDataFactory factory{&resources,Loader()};
    BatchTextureCache textures{&resources};
    CD3DDevice device;
    std::unique_ptr<BatchAtlas> atlas;
    std::unique_ptr<PrimBatcher> batch;
    unsigned buildCount=0;
    std::shared_ptr<CD3DBatchTexture> white;
    CD3DFont::Cache fonts;
    EconomyOverlay economy;
    std::unique_ptr<StrategicIconRenderer> icons;
    D3DShaderLibrary* shaders;
    unsigned resourceCount=0;
    ProjectileIcons projectiles;
    ProjectileTrails trails;

    explicit Graphics(ShaderBindings& library) : shaders(dynamic_cast<D3DShaderLibrary*>(&library)) {
        resources.Initialize();
        economy.fonts=&fonts;
        white=textures.Solid(0xffffffffu);
        device.SetResources(std::make_unique<CD3DDeviceResources>());
        atlas=std::make_unique<BatchAtlas>(device);
        batch=std::make_unique<PrimBatcher>(device,*atlas,library);
    }
};

UnitOverlay::UnitOverlay(ShaderBindings& library) : graphics(std::make_unique<Graphics>(library)) {}
UnitOverlay::~UnitOverlay()=default;

void UnitOverlay::LoseResources() {
    // A completed HUD batch can still own the previous frame's fog mask.
    graphics->batch->ReleaseTextures();
    graphics->device.GetResources()->LoseResources();
}
void UnitOverlay::RestoreResources() {
    graphics->device.GetResources()->RestoreResources(false);
}

namespace {
class ResourceSubmission final : public ResourceIconTarget {
    PrimBatcher& batch;
    BatchTextureCache& cache;
    D3DShaderLibrary* shaders;
    std::shared_ptr<CD3DBatchTexture> textures[2];
    unsigned index=0;
public:
    bool ok=true;
    ResourceSubmission(PrimBatcher& batch,BatchTextureCache& textures,D3DShaderLibrary* shaders)
        : batch(batch),cache(textures),shaders(shaders) {}
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* technique) override {
        batch.Select(technique);
        ok=batch.Programs().Program()>=0 && shaders;
    }
    bool Bind(const char* path,unsigned border,unsigned& width,unsigned& height) override {
        auto& texture=textures[index++];
        texture=cache.File(path,border);
        if (!texture) return false;
        width=texture->width;
        height=texture->height;
        batch.SetTexture(texture);
        return true;
    }
    void SetTime(float elapsed) override {
        if (shaders) shaders->SetTime(elapsed);
    }
};

class ProjectileSubmission final : public ProjectileIndicatorTarget {
    PrimBatcher& batch;
    BatchTextureCache& cache;
public:
    bool ok=true;
    ProjectileSubmission(PrimBatcher& batch,BatchTextureCache& textures)
        : batch(batch),cache(textures) {}
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* name) override {
        batch.Select(name);
        if (batch.Programs().Program()<0) ok=false;
    }
    IconTexture File(const char* path) override { return cache.File(path,0); }
    IconTexture Solid(unsigned color) override { return cache.Solid(color); }
    void Bind(const IconTexture& texture) override { batch.SetTexture(texture); }
};

class BarSubmission final : public LifeBarTarget,public LifeBarFont,public BuildOrderTarget {
    PrimBatcher& batch;
    CD3DFont::Cache& cache;
    CD3DFont::Ptr font;
    const std::shared_ptr<CD3DBatchTexture>& white;
public:
    bool ok=true;
    BarSubmission(PrimBatcher& batch,CD3DFont::Cache& cache,const std::shared_ptr<CD3DBatchTexture>& white)
        : batch(batch),cache(cache),white(white) {}
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* technique) override {
        batch.Select(technique);
        if (batch.Programs().Program()<0) ok=false;
    }
    void White() override { batch.SetTexture(white); }
    LifeBarFont& Font() override { return *this; }
    bool Acquire(int size,const char* name) override {
        if (!font) font=cache.Get(size,name);
        if (!font) ok=false;
        return bool(font);
    }
    float Width(const char* text) override { return font->Width(text); }
    float Height() const override { return font->Metrics().height; }
    void Text(Point2 p,const char* text,unsigned color) override {
        font->Draw(text,batch,{p.x,p.y},color);
    }
};

class Submission final : public SelectionTarget {
    PrimBatcher& batch;
    BatchTextureCache& cache;
    const Camera& camera;
    const UserFrameReceiver& frame;
    const RenderSelectParams& params;
    std::shared_ptr<CD3DBatchTexture> texture;
public:
    bool ok=true;
    unsigned count=0;
    Submission(PrimBatcher& batch,BatchTextureCache& cache,const Camera& camera,
               const UserFrameReceiver& frame,const RenderSelectParams& params)
        : batch(batch),cache(cache),camera(camera),frame(frame),params(params) {}
    void View(const Camera& view) override {
        batch.SetView(view.matrices.view);
        batch.SetProjection(view.matrices.projection);
    }
    void Select(const char* name) override {
        batch.Select(name);
        if (batch.Programs().Program()<0) ok=false;
    }
    bool Load(const char* path) override {
        texture=cache.File(path,1);
        if (!texture) ok=false;
        return bool(texture);
    }
    void Bind() override { batch.SetTexture(texture); }
    void Emit(const UserEntity& entity,float fraction,float scale) override {
        auto it=frame.Entries().find(entity.mId.value);
        if (it==frame.Entries().end() || it->second.object.get()!=&entity || !entity.mBlueprint) return;
        const auto& record=it->second;
        if (!record.data.mScmResource) return;
        // Retain this frame's scale and interpolate locally. Picking can
        // already have cached a different simulation fraction on the record.
        auto pose=record.pose;
        SelectionModel model{pose,record.data,record.data.mScmResource->Bounds(),
                             *entity.mBlueprint,dynamic_cast<const UserUnit*>(&entity)!=nullptr};
        EmitSelectionBrackets(batch,camera,params,model,fraction,scale);
        ++count;
    }
    void Flush() override { batch.Flush(); }
};
} // namespace

ResourceFactoryHost& UnitOverlay::ResourceHost() { return graphics->resources; }
BatchTextureCache& UnitOverlay::Textures() { return graphics->textures; }
PrimBatcher& UnitOverlay::Primitives() { return *graphics->batch; }

const StrategicIconState& UnitOverlay::LoadIcons(const LuaObject& colors,lua_State* ui) {
    graphics->icons=std::make_unique<StrategicIconRenderer>(graphics->textures,colors,ui);
    return graphics->icons->State();
}

unsigned UnitOverlay::IconCount() const { return graphics->icons ? graphics->icons->Count() : 0; }
unsigned UnitOverlay::ResourceCount() const { return graphics->resourceCount; }

bool UnitOverlay::DrawIcons(UserFrameReceiver& frame,const UserOrderContext& orders,
                            const StrategicIconFrame& view,const StrategicIconSettings& settings) {
    return graphics->icons && graphics->icons->Draw(*graphics->batch,frame,orders,view,settings);
}

bool UnitOverlay::DrawResources(const Camera& camera,const IResources& deposits,const STIMap& map,
                                float elapsed,const ResourceIconSettings& settings) {
    ResourceSubmission target(*graphics->batch,graphics->textures,graphics->shaders);
    graphics->resourceCount=DrawResourceIcons(target,camera,deposits,map.Heights().View(),
                                               map.PlayableArea(),elapsed,settings);
    return target.ok;
}

bool UnitOverlay::DrawProjectiles(UserFrameReceiver& frame,const UserOrderContext& orders,
                                  const Camera& camera,float distance,float fraction,float elapsed,
                                  const ProjectileIndicatorSettings& settings) {
    ProjectileSubmission target(*graphics->batch,graphics->textures);
    graphics->projectiles.Draw(target,frame,orders,camera,distance,fraction,elapsed,settings);
    return target.ok;
}

bool UnitOverlay::DrawProjectileArcs(UserFrameReceiver& frame,const Camera& camera,float fraction,
                                      const ProjectileIndicatorSettings& settings) {
    ProjectileSubmission target(*graphics->batch,graphics->textures);
    graphics->trails.Draw(target,frame,camera,fraction,settings);
    return target.ok;
}

bool UnitOverlay::DrawSelection(const Camera& camera,const UserFrameReceiver& frame,
                                const UserOrderContext& orders,float fraction,float seconds) {
    Submission draw(*graphics->batch,graphics->textures,camera,frame,selection.style.params);
    selection.Draw(draw,camera,orders,fraction,seconds);
    bracketCount=draw.count;
    return draw.ok;
}

unsigned UnitOverlay::BuildCount() const { return graphics->buildCount; }
bool UnitOverlay::DrawBuildOrders(const Camera& camera,const UserOrderContext& orders,const STIMap& map) {
    BarSubmission draw(*graphics->batch,graphics->fonts,graphics->white);
    graphics->buildCount=Moho::draw::DrawBuildOrders(draw,camera,orders.commands,orders.entities,map);
    return draw.ok;
}
bool UnitOverlay::DrawEconomy(IUIManager& manager,const UserFrameReceiver& frame,
                              const CameraUpdate& visible,const Camera& camera,float fraction) {
    if (EconomyOverlaySettings::hide) return true;
    DrawEconomyOverlay(*graphics->batch,graphics->economy,manager,graphics->textures,
                       camera,frame.Entries(),visible.FocusUnits(),fraction);
    return graphics->batch->Programs().Program()>=0;
}
void UnitOverlay::ClearEconomyLabels() {
    graphics->economy.labels.Clear();                                          // 0xc200b3
}

bool UnitOverlay::DrawBars(UserFrameReceiver& frame,const UserOrderContext& orders,
                           const LifeBarView& view,const LifeBarSettings& settings) {
    BarSubmission draw(*graphics->batch,graphics->fonts,graphics->white);
    barCount=DrawLifeBars(draw,frame,orders,view,frame.Visible(view.camera),settings);
    return draw.ok;
}
} // namespace Moho::draw
