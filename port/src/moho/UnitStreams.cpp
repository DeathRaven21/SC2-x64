#include "UnitStreams.h"
#include "SkinAxes.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/MeshFormatter.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Moho::draw {
using namespace gpg::gal;

gpg::Vector4 UnitUV(const STIUVManipulators& entries,unsigned index,float fraction) {
    if (index>=entries.size()) return {0,1,0,0};                               // 0x1098340
    const float* values=entries[index].mValues;
    auto at=[&](int axis) { return values[axis]+(values[axis+3]-values[axis])*fraction; };
    float u=at(0),v=at(1),s,c;
    gpg::SinCos(at(2),s,c);
    // Rotation about the center of the texture. Retain the two separate
    // half-unit terms to match the single-precision operations.
    return {s,c,(s*v+c*u)+s*.5f+c*.5f-.5f,(-(s*u)+c*v)+s*-.5f+c*.5f-.5f};
}

namespace {
SkinMatrix WorldMatrix(const UserMesh& mesh) {
    SkinMatrix matrix;
    auto axes=SkinAxes(mesh.transform.rotation);
    auto scale=mesh.Scale();
    for (int i=0;i<3;++i) {
        auto row=axes.row[i]*scale[i];
        matrix.row[i]={row.x,row.y,row.z,mesh.transform.position[i]};
    }
    return matrix;
}

void SetLights(MeshVertex& vertex,const UserMesh& mesh) {                     // 0x9d5070
    for (unsigned i=0;i<2;++i) {
        const auto& light=mesh.lights[i];
        if (!light) {
            vertex.instanceBytes[1+i]=0;
            std::fill_n(vertex.instanceData+2+4*i,4,0.f);
            continue;
        }
        vertex.instanceBytes[1+i]=light->index;
        auto* fields=vertex.instanceData+2+4*i;
        fields[0]=light->position.x;
        fields[1]=light->position.y;
        fields[2]=light->position.z;
        fields[3]=1.f/light->radius;
    }
}

bool Upload(VertexBuffer& buffer,const void* bytes,unsigned size) {
    auto* dst=buffer.Lock(0,size,VertexBuffer::Discard);
    if (!dst) return false;
    std::memcpy(dst,bytes,size);
    buffer.Unlock();
    return true;
}
} // namespace

void UnitStreams::Reset() {
    // The partial reset drops all six GPU buffer sets. The CPU staging
    // storage and SCM stay alive until the LOD itself is released.
    instances.reset();
    uv.clear();
    for (auto& set:slots) {
        set.instances.reset();
        std::vector<Buffer>().swap(set.uv);
    }
    first=nullptr;
    previous.clear();
    count=capacity=perBatch=0;
}

bool UnitStreams::Reserve(Device& device,const UserMesh& mesh,unsigned n,unsigned rows,
                          unsigned width,bool animated,const std::vector<bool>& animateUV) {
    bool compatible=source==mesh.resource && skinned==animated && stride==width && bones==rows &&
                    uvData.size()==animateUV.size();
    if (compatible) {
        for (std::size_t i=0;i<animateUV.size();++i)
            if (animateUV[i]!=!uvData[i].empty()) { compatible=false; break; }
        if (compatible && n<=capacity) return true;
    }
    unsigned limit=72/rows;
    if (!animated) {
        auto triangles=mesh.resource->Header().indices/3;
        if (!triangles) return false;
        limit=std::min(72u,device.GetContext().maxPrimitiveCount/triangles);
    }
    if (!limit) return false;
    if (mesh.capacityStep>1) {
        auto step=unsigned(mesh.capacityStep);
        uint64_t rounded=uint64_t(std::ceil(float(n)/float(step)))*step;
        if (rounded<n || rounded>UINT32_MAX) return false;
        n=unsigned(rounded);
    }
    if (n>UINT32_MAX/std::max(width,16u)) return false;
    std::array<Slot,6> next;
    for (auto& b:next) {
        b.instances=device.CreateVertexBuffer(VertexBufferContext(3,n,width,2));
        if (!b.instances) return false;
    }
    for (auto& b:next) {
        b.uv.resize(animateUV.size());
        for (std::size_t i=0;i<animateUV.size();++i) if (animateUV[i]) {
            b.uv[i]=device.CreateVertexBuffer(VertexBufferContext(3,n,16,2));
            if (!b.uv[i]) return false;
        }
    }
    instanceBytes.resize(std::size_t(n)*width);
    uvData.clear();
    uvData.resize(animateUV.size());
    for (std::size_t i=0;i<animateUV.size();++i)
        if (animateUV[i]) uvData[i].resize(n);
    source=mesh.resource;
    skinned=animated;
    stride=width;
    capacity=n;
    perBatch=std::min(n,limit);
    bones=rows;
    slots=std::move(next);
    first=nullptr;
    return true;
}

bool UnitStreams::Prepare(Device& device,const std::vector<const UserMesh*>& group,
                          const std::vector<bool>& animateUV,bool animated,unsigned lights) {
    if (group.empty() || !group.front() || group.size()>UINT32_MAX || !Device::GetInstance()) return false;
    const auto& mesh=*group.front();
    if (!mesh.resource || mesh.sections.size()!=animateUV.size() ||
        (animated && (mesh.palette.empty() || mesh.palette.size()>72))) return false;
    for (const auto* item:group) {
        if (!item || item->resource!=mesh.resource || item->sections.size()!=animateUV.size() ||
            (animated && item->palette.size()!=mesh.palette.size())) return false;
        for (std::size_t i=0;i<animateUV.size();++i)
            if (item->sections[i].material!=mesh.sections[i].material) return false;
    }
    const auto* formatter=MeshFormatter::Select(mesh.resource->Influences());
    if (!formatter || !Reserve(device,mesh,unsigned(group.size()),animated?unsigned(mesh.palette.size()):1,
                               formatter->Stride(1),animated,animateUV)) return false;
    // 0x9ed870. The depth pass can reuse the color pass when the range,
    // frame and interpolation time are identical and no lights need updating.
    if (!lights && first==group.data() && lastTick==mesh.tick && lastFraction==mesh.fraction &&
        previous==group) return true;
    first=nullptr;
    count=0;
    palette.clear();
    palette.reserve(group.size()*bones);
    MeshVertex vertex{};
    unsigned index=0;
    for (const auto* item:group) {
        if (animated) palette.insert(palette.end(),item->palette.begin(),item->palette.end());
        else palette.push_back(WorldMatrix(*item));
        vertex.instanceBytes[0]=std::uint8_t((index%perBatch)*bones);
        vertex.instanceData[0]=item->health;
        vertex.instanceData[1]=item->effect;
        if (lights) SetLights(vertex,*item);
        formatter->Pack(1,instanceBytes.data()+std::size_t(stride)*index,vertex);
        for (std::size_t i=0;i<animateUV.size();++i)
            if (animateUV[i]) uvData[i][index]=UnitUV(item->manipulators,unsigned(i),item->fraction);
        ++index;
    }
    slot=(slot+1)%6;
    const auto& active=slots[slot];
    if (!Upload(*active.instances,instanceBytes.data(),stride*index)) return false;
    for (std::size_t i=0;i<active.uv.size();++i)
        if (active.uv[i] && !Upload(*active.uv[i],uvData[i].data(),16*index)) return false;
    instances=active.instances;
    uv=active.uv;
    count=index;
    previous=group;
    first=group.data();
    lastTick=mesh.tick;
    lastFraction=mesh.fraction;
    return true;
}
} // namespace Moho::draw
