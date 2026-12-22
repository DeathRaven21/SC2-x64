#pragma once
#include "GroundDecalMaterials.h"
#include "GroundDecalAtlas.h"
#include "TerrainDraw.h"
#include "gpg/FrameCommands.h"
#include <map>

namespace gpg::gal { class Renderer; }
namespace Moho {
struct SimFrame;
namespace draw {

struct GroundDecalCounts {
    // Resident material entries persist even when their last decal expires.
    unsigned groups=0,retained=0,uploads=0;
    // Reset at the start of each projected view.
    unsigned visible=0,draws=0,indices=0;
    unsigned diffuse=0,normal=0,both=0;
};

// Dynamic terrain decals from player updates. The terrain, its chunk trees,
// resources, device and shader library outlive this queue.
class GroundDecalPass {
    struct Item {
        GroundDecalMesh mesh;
        unsigned id,expires;
        BoundsTree::Node* leaf=nullptr;
    };
    struct Group : GroundDecalMaterial<std::unique_ptr<Item>,BoundsTree> {
        bool Ready() const;
        bool Upload(gpg::gal::Device&);
    };
    struct Program {
        int id=-1;
        ShaderBinding slots[2];
    };
    struct Surfaces {
        unsigned width=0,height=0;
        std::shared_ptr<gpg::gal::RenderTarget> diffuse,normal;
    };
    std::map<GroundDecalKey,Group> groups;
    Program programs[7];
    std::shared_ptr<gpg::gal::VertexFormat> formats[3];
    Surfaces surfaces[2];
    GroundDecalCounts counts;
    bool initialized=false,good=true;
    bool Setup(gpg::gal::Device&,ShaderBindings&);
    bool Resize(gpg::gal::Device&,Surfaces&,unsigned width,unsigned height);
    bool Cull(const Frustum&);
    void Remove(unsigned id);
public:
    GroundDecalPass()=default;
    GroundDecalPass(GroundDecalPass&&)=default;
    GroundDecalPass& operator=(GroundDecalPass&&)=default;
    ~GroundDecalPass() { Clear(); }                                             // 0x9cf150
    void Clear();                                                             // 0x9cf1c0
    bool Good() const { return good; }
    bool Ready() const;
    void ReleaseTargets() {                                                     // 0xa1a580
        for (auto& target:surfaces) target={};
    }
    bool ResizeHead(gpg::gal::Device& device,unsigned head,unsigned w,unsigned h) {
        return head<2 && Resize(device,surfaces[head],w,h);
    }
    const GroundDecalCounts& Counts() const { return counts; }
    bool Update(const std::vector<SDecalInfo>& added,const std::vector<unsigned>& removed,int tick,
                const std::vector<TerrainVertex>&,const std::vector<TerrainMesh::Chunk>&,
                gpg::gal::Device&,ID3DDeviceResources&);

    // 0xa1a630. The caller has already filled the terrain depth surface. On
    // success SceneDepth keeps these textures and rebinds its own outputs.
    template<class Render>
    bool Project(const Camera& camera,unsigned head,TerrainTargets& inputs,
                 Render& renderer,ShaderBindings& library,GroundDecalAtlas* atlas=nullptr,
                 ID3DDeviceResources* resources=nullptr,bool dynamic=true) {
        counts.visible=counts.draws=counts.indices=0;
        counts.diffuse=counts.normal=counts.both=0;
        inputs.decalDiffuse=inputs.decalNormal=nullptr;
        if (!good || head>=2) return good=false;
        auto& targets=surfaces[head];
        gpg::gal::Viewport vp{};
        renderer.GetViewport(vp);
        if (!Resize(renderer,targets,vp.width,vp.height) ||
            (!initialized && !Setup(renderer,library))) return good=false;
        if (atlas) {
            if (!resources || !atlas->Upload(renderer,*resources)) return good=false;
            atlas->Cull(camera.world);
        }
        const bool packed=atlas && !atlas->visible.empty();
        if (!(dynamic && Cull(camera.world)) && !packed) return false;
        library.SetViewProjection(camera.matrices.viewProjection);
        gpg::gal::OutputContext current;
        renderer.GetOutput(current);
        renderer.SetOutput({targets.diffuse,targets.normal,current.depth,~0u,~0u});
        renderer.Clear(true,false,false,0,1.f,0);
        inputs.decalDiffuse=targets.diffuse.get();
        inputs.decalNormal=targets.normal.get();

        auto bind=[&](const Program& program,const auto& sheets) {
            for (unsigned slot=0;slot<2;++slot) {
                const auto& binding=program.slots[slot];
                if (!binding.stages) continue;
                for (auto stage:*binding.stages) {
                    auto& sheet=sheets[slot];
                    auto tex=sheet ? sheet->GetTexture() : nullptr;
                    if (tex) tex->Bind(stage);
                    else renderer.GetPipelineState()->ClearTexture(stage);
                    library.SetSampler(stage,binding.sampler);
                }
            }
        };

        // 0xa1a830. All static ranges share the same atlas textures.
        if (packed && (atlas->sheets[0] || atlas->sheets[1])) {
            const auto& program=programs[atlas->sheets[1] ? (atlas->sheets[0] ? 2 : 1) : 0];
            renderer.SetLayout(formats[0]);
            renderer.SetIndexBuffer(atlas->ib);
            renderer.SetVertexBuffer(0,atlas->vb,1,0);
            if (program.id!=-1) library.SetProgram(program.id);
            bind(program,atlas->sheets);
            for (auto& r:atlas->visible) {
                renderer.DrawIndexed({4,r.minVertex,r.maxVertex-r.minVertex+1,
                                      r.endIndex-r.firstIndex,r.firstIndex,0});
                ++counts.draws;
                counts.indices+=r.endIndex-r.firstIndex;
            }
        }
        if (!dynamic) return true;

        // 0xa1ab50. A single visible bounds leaf enables the entire batch.
        for (const auto& entry:groups) {
            const auto& group=entry.second;
            if (!group.visible || !group.Ready()) continue;
            const bool diffuse=bool(group.sheets[0]),normal=bool(group.sheets[1]);
            if (!diffuse && !normal) continue;
            const auto& program=programs[normal ? (diffuse ? 6 : 5) : 3];
            renderer.SetLayout(formats[normal ? 2 : 1]);
            if (program.id!=-1) library.SetProgram(program.id);
            renderer.SetIndexBuffer(group.ib);
            renderer.SetVertexBuffer(0,group.vb,1,0);
            bind(program,group.sheets);
            renderer.DrawIndexed({4,0,group.vertices,group.indices,0,0});
            ++counts.draws;
            counts.indices+=group.indices;
            if (!normal) ++counts.diffuse;
            else if (!diffuse) ++counts.normal;
            else ++counts.both;
        }
        return true;
    }
};

class GroundDecals {
    gpg::gal::Renderer& renderer;
    ShaderBindings& library;
    ID3DDeviceResources& resources;
    const TerrainMesh& terrain;
    GroundDecalPass pass;
public:
    GroundDecals(gpg::gal::Renderer& r,ShaderBindings& l,ID3DDeviceResources& d,const TerrainMesh& t)
        : renderer(r),library(l),resources(d),terrain(t) {}
    bool Apply(const SimFrame&);
    bool ProjectDecals(const Camera&,unsigned head,TerrainTargets&);
    bool ProjectDecals(const Camera&,unsigned head,TerrainTargets&,
                       GroundDecalAtlas&,bool dynamic=true);
    void ReleaseTargets() { pass.ReleaseTargets(); }                           // 0xa1a3d0
    bool Good() const { return pass.Good(); }
    bool Ready() const { return pass.Ready(); }
    const GroundDecalCounts& Counts() const { return pass.Counts(); }
};
} // namespace draw
} // namespace Moho
