#pragma once
#include "TerrainSurface.h"
#include "Camera.h"
#include "BoundsTree.h"
#include "gpg/Texture.h"
#include "gpg/RenderTargets.h"
#include "gpg/PipelineState.h"

namespace Moho { class UserMesh; }
namespace Moho::draw {
enum class TerrainPhase : unsigned { Decals,Base,Light,Z,Depth,Visibility };

// Borrow the frame's targets during submission. The shadow map can be
// supplied by either a color texture or a hardware depth texture.
struct TerrainTargets {
    gpg::gal::RenderTarget* decalDiffuse=nullptr;
    gpg::gal::RenderTarget* decalNormal=nullptr;
    gpg::gal::RenderTarget* shadow=nullptr;
    gpg::gal::DepthStencilTarget* shadowDepth=nullptr;
    gpg::gal::RenderTarget* depth=nullptr;
    gpg::gal::RenderTarget* fogIntel=nullptr;
    gpg::gal::RenderTarget* refraction=nullptr;
    gpg::gal::RenderTarget* reflection=nullptr;
};

// The scene calls a smaller entry point for each layer. Keep frame textures
// that should be unavailable to that layer out of its sampler set.
struct TerrainLayer {
    unsigned view;
    TerrainPhase phase;
    bool water,blend;
    TerrainTargets targets;

    static TerrainLayer Depth(unsigned view,bool water,bool linear,bool visibility,
                              gpg::gal::RenderTarget* fogIntel);                // 0xa13760
    static TerrainLayer Opaque(unsigned view,const TerrainTargets&);            // 0xa137e0
    static TerrainLayer Blended(unsigned view);                                 // 0xa13860
    static TerrainLayer Water(const TerrainTargets&);                           // 0xa138c0
};

struct TerrainLight {
    gpg::Vector3 position,direction;
    float ramp=0,radius=0;
    bool affectsTerrain=false;
    std::uint8_t index=0;                                                      // +0x50
};
class TerrainLights {
    BoundsTree tree;
public:
    using Node=BoundsTree::Node;
    explicit TerrainLights(SharedRandom* random=nullptr):tree(random) {}
    // The caller owns the light and must keep its address stable until removal.
    Node& Add(TerrainLight& light,const gpg::AxisAlignedBox& bounds) {
        return tree.Add(&light,bounds);
    }
    void Update(Node& node,const gpg::AxisAlignedBox& bounds) { tree.Update(node,bounds); }
    void Remove(Node& node) { tree.Remove(node); }
    void Cull(const Frustum& f) { tree.SetVisibility(f); }
    unsigned ForUnit(const Box3f&,float radius,UserMesh&) const;                // 0x9d4e00
    void Query(const gpg::AxisAlignedBox&,std::vector<const TerrainLight*>&) const; // 0x9d4d20
};

// 0xa16bd0. Water and ground visit the same bindings in different sequences.
// The saved stage vectors come from the program library and may be empty.
template<class Render,class Shaders>
void ApplyTerrain(Render& renderer,Shaders& library,const TerrainMaterial& m,
                  const TerrainSurface& surface,TerrainPhase phase,const TerrainTargets& frame) {
    using Pass=TerrainPass;
    const Pass* passes[]{&surface.decals,&surface.base,&surface.light,
                        &surface.z,&surface.depth,&surface.visibility};
    const auto& pass=*passes[unsigned(phase)];
    if (pass.program==-1) return;
    library.SetProgram(pass.program);
    library.SetTextureScroll(m.scrollU,m.scrollV);
    auto bind=[&](Pass::Slot slot,auto set) {
        auto& binding=pass.bindings[slot];
        if (!binding.stages) return;
        for (auto stage:*binding.stages) {
            if (!set(stage)) renderer.GetPipelineState()->ClearTexture(stage);
            library.SetSampler(stage,binding.sampler);
        }
    };
    auto texture=[&](unsigned index,unsigned stage) {
        auto& sheet=surface.textures[index];
        if (!sheet) return false;
        auto tex=sheet->GetTexture();
        if (!tex) return false;
        tex->Bind(stage);
        return true;
    };
    auto local=[&](Pass::Slot slot) {
        bind(slot,[&](unsigned stage){return texture(slot,stage);});
    };
    if (m.water) {
        for (auto slot:{Pass::Diffuse1,Pass::Diffuse2,Pass::Normal1,Pass::Normal2,
                        Pass::Normal3,Pass::Normal4}) local(slot);
    } else {
        for (auto slot:{Pass::Diffuse1,Pass::Normal1,Pass::Diffuse2,Pass::Normal2,
                        Pass::DetailNormals,Pass::RNMSlice0,Pass::RNMSlice1,Pass::RNMSlice2}) local(slot);
    }
    for (auto slot:{Pass::Mask1,Pass::Mask2,Pass::Ramp,Pass::Environment,Pass::LightRamp}) local(slot);
    auto target=[&](Pass::Slot slot,auto* resource) {
        bind(slot,[&](unsigned stage) {
            if (!resource) return false;
            resource->Bind(stage);
            return true;
        });
    };
    target(Pass::DecalDiffuse,frame.decalDiffuse);
    target(Pass::DecalNormal,frame.decalNormal);
    if (frame.shadowDepth) target(Pass::Shadow,frame.shadowDepth);
    else target(Pass::Shadow,frame.shadow);
    target(Pass::Depth,frame.depth);
    target(Pass::Refraction,frame.refraction);
    target(Pass::Reflection,frame.reflection);
    if (frame.fogIntel) target(Pass::FogIntel,frame.fogIntel);
    else bind(Pass::FogIntel,[&](unsigned stage){return texture(TerrainSurface::Black,stage);});
}

// 0xa13970. A view retains its culled lists while multiple render phases run.
// A depth or visibility pass draws infinite-distance chunks using Z alone.
template<class Render,class Shaders>
bool DrawTerrain(Render& renderer,Shaders& shaders,ID3DDeviceResources& resources,
                 TerrainRenderData& gpu,const TerrainMesh& mesh,const Camera& camera,
                 unsigned view,TerrainPhase phase,bool water,bool blend,
                 const TerrainTargets& frame,const TerrainLights* lights=nullptr) {
    if (view>=2 || unsigned(phase)>unsigned(TerrainPhase::Visibility)) return false;
    if (!gpu.geometry.Format() && !gpu.Upload(mesh,renderer,resources,shaders)) return false;
    if (gpu.surfaces.size()!=mesh.Chunks().size()) return false;
    bool depth=phase>=TerrainPhase::Z;
    shaders.SetViewProjection(camera.matrices.viewProjection);
    renderer.SetIndexBuffer(gpu.geometry.Indices());
    renderer.SetVertexBuffer(0,gpu.geometry.Vertices(),1,0);
    renderer.SetLayout(gpu.geometry.Format());
    for (std::size_t i=0;i<gpu.surfaces.size();++i) {
        const auto& chunk=mesh.Chunks()[i];
        const auto& visible=chunk.visible[view];
        const auto& surface=gpu.surfaces[i];
        const auto& material=chunk.material;
        if (visible.empty() || material.water!=water || surface.blend!=blend) continue;
        auto submit=[&](const std::vector<TerrainMesh::Range>& ranges) {
            const auto& span=chunk.tree.mesh;
            for (auto& r:ranges)
                renderer.DrawIndexed(gpg::gal::DrawIndexedContext(
                    4,r.minVertex,r.maxVertex-r.minVertex+1,r.endIndex-r.firstIndex,
                    span.baseIndex+r.firstIndex,int(span.baseVertex)));
        };
        ApplyTerrain(renderer,shaders,material,surface,
                     depth && material.infinite?TerrainPhase::Z:phase,frame);
        submit(visible);
        if (depth || !lights) continue;
        std::vector<const TerrainLight*> candidates;
        lights->Query(chunk.tree.root->box,candidates);
        bool active=false;
        std::vector<TerrainMesh::Range> ranges;
        for (auto* light:candidates) {
            ranges.clear();
            auto p=light->position;
            chunk.tree.VisibleRanges({p,light->radius},camera.world,ranges);
            if (ranges.empty()) continue;
            if (!active) ApplyTerrain(renderer,shaders,material,surface,TerrainPhase::Light,frame);
            active=true;
            auto d=light->direction;
            shaders.SetLight({p.x,p.y,p.z,1.f/light->radius},{d.x,d.y,d.z,light->ramp});
            submit(ranges);
        }
    }
    return true;
}

template<class Render,class Shaders>
bool DrawTerrain(Render& renderer,Shaders& shaders,ID3DDeviceResources& resources,
                 TerrainRenderData& gpu,const TerrainMesh& mesh,const Camera& camera,
                 const TerrainLayer& layer,const TerrainLights* lights=nullptr) {
    return DrawTerrain(renderer,shaders,resources,gpu,mesh,camera,layer.view,layer.phase,
        layer.water,layer.blend,layer.targets,lights);
}
} // namespace Moho::draw
