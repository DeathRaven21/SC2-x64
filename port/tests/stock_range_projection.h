#pragma once
#include "stock_frame_view.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/RangeGraphics.h"
#include "../src/moho/RangeLayers.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/SceneTargets.h"

namespace stockplay {
using namespace Moho;

// The stand-alone view has its own GAL renderer and shader library. Reuse
// the native range shaders, instancing, alternating buffers and frame quad.
struct PlayerRangePass final : RangeLayers {
    stockframe::View& view;
    RangeRenderer& range;
    CD3DDepthStencil emptyDepth;
    RangeGraphics<gpg::gal::Renderer,PlayerRangePass,PlayerRangePass> graphics;
    explicit PlayerRangePass(stockframe::View& v,RangeRenderer& r)
        : view(v),range(r),graphics{r,v.renderer,*this,v.library,*this} {}

    // CD3DDevice::Initialize creates its default depth as an empty wrapper.
    // The stand-alone renderer only has a world depth target, which must
    // survive the map pass unchanged.
    CD3DDepthStencil* DefaultDepth() { return &emptyDepth; }
    void Draw(const VertexRange& vertices,unsigned topology) {
        CD3DDevice::Get().Draw(vertices,topology);
    }
    void Draw(const gpg::Vector4& color,const RangeRings& rings,bool cutout) override {
        graphics.Draw(color,rings,cutout);
    }
    void GlobalColor(const gpg::Vector4& color) {
        const auto& c=view.library.Constants();
        c.SetVector(ShaderConstants::Device(),c[ShaderSemantic::GlobalColor],color);
    }
    void Offset(float x,float y) override {
        const auto& c=view.library.Constants();
        c.SetVector2(ShaderConstants::Device(),c[ShaderSemantic::ScreenTexOffset],x,y);
    }
    unsigned Width(unsigned) override { return terrainframe::width; }
    unsigned Height(unsigned) override { return terrainframe::height; }

    // Resource sheets retain a device pointer. The player's texture pool
    // does not attach a CD3DDevice, so use its cached layout with a native
    // quad sheet owned exclusively by RangeRenderer.
    struct Sheets final : ID3DDeviceResources {
        ID3DDeviceResources& source;
        explicit Sheets(ID3DDeviceResources& source):source(source) {}
        ID3DVertexFormat* GetVertexFormat(unsigned type) override { return source.GetVertexFormat(type); }
        ID3DVertexSheet* CreateVertexSheet(unsigned usage,unsigned count,ID3DVertexFormat* format) override {
            return new CD3DVertexSheet(&CD3DDevice::Get(),format,count,usage);
        }
        std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watch,bool fallback) override {
            return source.LoadTexture(path,watch,fallback);
        }
    };

    bool Prepare(draw::SceneTargets& masks) {
        if (!range.geometry) {
            Sheets sheets(view.device);
            range.Initialize(view.renderer,sheets,view.library);
        }
        if (!range.geometry || !range.indices || !range.format || !range.quad.sheet ||
            !range.quad.sheet->GetStream(0) || !range.quad.sheet->GetStream(0)->GetBuffer() ||
            range.featherIn<0 || range.featherOut<0 || range.blend<0 || !range.sourceMap.stages)
            return false;
        for (auto& stream:range.instances) if (!stream) return false;
        auto& map=*view.world.map;
        masks.AllocateVisibility(view.renderer,map.Width(),map.Height());
        if (!masks.temporary[0] || !masks.visibility[0]) return false;
        // SceneWorld changes FogIntel after the depth pass writes visibility.
        using Settings=draw::SceneRenderSettings;
        const auto& c=view.library.Constants();
        const auto& camera=view.controller;
        const long double zoom=static_cast<long double>(camera.Distance())/camera.MaxDistance();
        const long double nearAmount=Settings::intelNearZoomAmount;
        const float weight=float(nearAmount+(Settings::intelFarZoomAmount-nearAmount)*zoom);
        c.SetVector(ShaderConstants::Device(),c[ShaderSemantic::FogIntel],
                    {1.f/map.Width(),1.f/map.Height(),Settings::intelFeather,weight});
        return true;
    }
    void Finish() {
        if (!range.pass) return;
        view.renderer.UnsetVertexBuffer(1);
        view.renderer.UnsetVertexBuffer(0);
        view.renderer.UnsetIndexBuffer();
        view.renderer.GetPipelineState()->ClearTextures();
    }
};
} // namespace stockplay
