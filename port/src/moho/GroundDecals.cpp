#include "GroundDecals.h"
#include "DecalBuffer.h"
#include "DrawBox.h"
#include "SimFrame.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/Renderer.h"
#include <algorithm>
#include <cstring>

namespace Moho::draw {
using namespace gpg::gal;

void GroundDecalPass::Clear() {
    for (auto& entry:groups) {
        auto& group=entry.second;
        for (auto& item:group.items) {
            group.tree.Remove(*item->leaf);
            item.reset();
        }
        group.items.clear();
    }
    groups.clear();
    counts={};
}

bool GroundDecalPass::Group::Ready() const {
    return (!sheets[0] || sheets[0]->IsReady()) && (!sheets[1] || sheets[1]->IsReady());
}

bool GroundDecalPass::Ready() const {
    if (!good) return false;
    for (const auto& entry:groups)
        if (!entry.second.items.empty() && !entry.second.Ready()) return false;
    return true;
}

bool GroundDecalPass::Group::Upload(Device& renderer) {                          // 0x9d1060
    ib.reset();
    vb.reset();
    indices=vertices=0;
    dirty=false;
    if (items.empty()) return true;
    const unsigned stride=sheets[1] ? 40 : 24;
    std::size_t nv=0,ni=0;
    for (auto& item:items) {
        if (item->mesh.Stride()!=stride) return false;
        ni+=item->mesh.indices.size();
        nv+=item->mesh.VertexCount();
    }
    const bool wide=nv>65535;
    if (nv>~0u/stride || ni>~0u/(wide ? 4 : 2)) return false;
    vertices=unsigned(nv);
    indices=unsigned(ni);
    IndexBufferContext ic(indices);
    if (wide) ic.format=2;
    ib=renderer.CreateIndexBuffer(ic);
    vb=renderer.CreateVertexBuffer({1,vertices,stride,1});
    if (!ib || !vb) return false;
    auto* index=ib->Lock(0,0,0);
    if (!index) return false;
    auto* vertex=static_cast<std::uint8_t*>(vb->Lock(0,0,0));
    if (!vertex) {
        ib->Unlock();
        return false;
    }
    unsigned offset=0,base=0;
    for (const auto& item:items) {
        auto& mesh=item->mesh;
        for (auto i:mesh.indices) {
            if (wide) static_cast<std::uint32_t*>(index)[offset++]=base+i;
            else static_cast<std::uint16_t*>(index)[offset++]=std::uint16_t(base+i);
        }
        std::memcpy(vertex,mesh.vertices.data(),mesh.vertices.size());
        vertex+=mesh.vertices.size();
        base+=mesh.VertexCount();
    }
    ib->Unlock();
    vb->Unlock();
    return true;
}

void GroundDecalPass::Remove(unsigned id) {                                      // 0x9cff10
    for (auto& entry:groups)
        for (auto& item:entry.second.items)
            if (item->id==id) {
                // Defer the deletion to the signed expiry check. Vertex data
                // keeps the original expiration if still drawn at tick one.
                item->expires=1;
                return;
            }
}

bool GroundDecalPass::Update(const std::vector<SDecalInfo>& added,
        const std::vector<unsigned>& removed,int tick,const std::vector<TerrainVertex>& terrain,
        const std::vector<TerrainMesh::Chunk>& chunks,Device& renderer,ID3DDeviceResources& device) {
    if (!good) return false;
    for (const auto& info:added) {                                               // 0x9cf3f0
        auto item=std::make_unique<Item>();
        item->id=info.mId;
        item->expires=info.mExpires;
        if (!item->mesh.Project(info,terrain,chunks)) continue;
        auto [where,fresh]=InsertGroundMaterial(groups,item->mesh.key);
        auto& group=where->second;
        if (fresh) {
            ++counts.groups;
            for (unsigned slot=0;slot<2;++slot) {
                auto& name=info.mTextures[slot];
                if (name.empty()) continue;
                auto& sheet=group.sheets[slot];
                sheet=device.LoadDeferredTexture(name.c_str(),nullptr,true);
                if (!sheet) return good=false;
            }
        }
        item->leaf=&group.tree.Add(item.get(),Enclose(item->mesh.box));
        group.Insert(group.items.size(),std::move(item));
        ++counts.retained;
        group.dirty=true;
    }
    for (auto id:removed) Remove(id);
    for (auto& entry:groups) {                                                   // 0x9cffd0
        auto& group=entry.second;
        auto& items=group.items;
        auto end=std::remove_if(items.begin(),items.end(),[&](const auto& item) {
            if (!item->expires || tick<=int(item->expires)) return false;
            group.tree.Remove(*item->leaf);
            --counts.retained;
            group.dirty=true;
            return true;
        });
        items.erase(end,items.end());
        if (!group.dirty) continue;
        if (!group.Upload(renderer)) return good=false;
        if (!group.items.empty()) ++counts.uploads;
    }
    return true;
}

bool GroundDecalPass::Cull(const Frustum& frustum) {                             // 0x9d00f0
    for (auto& entry:groups) {
        auto& group=entry.second;
        group.visible=group.tree.Intersects(frustum);
        if (group.visible) ++counts.visible;
    }
    return counts.visible!=0;
}

bool GroundDecalPass::Setup(Device& renderer,ShaderBindings& library) {          // 0xa191c0
    for (unsigned i=0;i<3;++i) {
        formats[i]=renderer.GetVertexFormat(6+i);
        if (!formats[i]) return false;
    }
    for (unsigned i=0;i<7;++i) {
        ShaderDefines defines{{"MRT","1"},{i<3 ? "STATIC" : "DYNAMIC","1"}};
        if (i==0 || i==3 || i==4) defines.emplace_back("DIFFUSE_ONLY","1");
        if (i==1 || i==5) defines.emplace_back("NORMAL_ONLY","1");
        if (i!=1 && i!=5) defines.emplace_back("DIFFUSE_MAP","1");
        if (i==1 || i==2 || i>=5) defines.emplace_back("NORMAL_MAP","1");
        auto& p=programs[i];
        const unsigned format=i<3 ? 6 : i==3 ? 7 : 8;
        p.id=library.GetProgram("/effects/decal.hlsl","Decal",defines,"TerrainDecalState",format,true,true);
        p.slots[0]=library.GetBinding(p.id,"DiffuseMap","AnisotropicSampler");
        p.slots[1]=library.GetBinding(p.id,"NormalMap","AnisotropicSampler");
    }
    return initialized=true;
}

bool GroundDecalPass::Resize(Device& renderer,Surfaces& targets,                // 0xa1a3e0
                             unsigned width,unsigned height) {
    if (!width || !height) return false;
    if (width==targets.width && height==targets.height) return true;
    RenderTargetContext context(width,height,2);
    targets={width,height,renderer.CreateRenderTarget(context),renderer.CreateRenderTarget(context)};
    return targets.diffuse && targets.normal;
}

bool GroundDecals::Apply(const SimFrame& frame) {
    return pass.Update(frame.mAddedDecals,frame.mRemovedDecals,frame.mTick,
                       terrain.Vertices(),terrain.Chunks(),renderer,resources);
}

bool GroundDecals::ProjectDecals(const Camera& camera,unsigned head,TerrainTargets& inputs) {
    return pass.Project(camera,head,inputs,renderer,library);
}

bool GroundDecals::ProjectDecals(const Camera& camera,unsigned head,TerrainTargets& inputs,
                                 GroundDecalAtlas& atlas,bool dynamic) {
    return pass.Project(camera,head,inputs,renderer,library,&atlas,&resources,dynamic);
}
} // namespace Moho::draw
