#include "TerrainBuffers.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/MeshFormatter.h"
#include "gpg/VertexFormat.h"
#include "../gpg/FloatMath.h"
#include <cstring>

namespace Moho {
namespace gal=gpg::gal;

gpg::Vector3 DecodeTerrainAxis(std::uint32_t packed) {
    gpg::Vector3 axis;
    for (int i=0;i<3;++i) {
        int value=(packed>>(i*10))&1023;
        // 0x200 remains positive. The signed correction starts at 0x201.
        if (value>512) value-=1024;
        axis[i]=float(value)*(1.f/511.f);
    }
    return axis;
}

void PackTerrainAxis(std::uint8_t* dest,std::uint32_t packed) {
    gal::Short4N(dest,DecodeTerrainAxis(packed));
}

bool TerrainBuffers::Upload(const TerrainMesh& mesh,gal::Device& device) {
    const auto& vertices=mesh.Vertices();
    const auto& indices=mesh.Indices();
    constexpr unsigned stride=44;
    if (vertices.empty() || indices.empty() || vertices.size()>UINT32_MAX/stride ||
        indices.size()>UINT32_MAX/4) return false;
    auto format=device.GetVertexFormat(5);
    if (!format || format->Strides().empty() || format->Strides()[0]!=stride) return false;
    gal::IndexBufferContext indexInfo(unsigned(indices.size()));
    indexInfo.format=2;
    auto ib=device.CreateIndexBuffer(indexInfo);
    if (!ib) return false;
    auto* triangles=ib->Lock(0,0,0);
    if (!triangles) return false;
    std::memcpy(triangles,indices.data(),4*indices.size());
    ib->Unlock();
    auto vb=device.CreateVertexBuffer(gal::VertexBufferContext(1,unsigned(vertices.size()),stride,1));
    if (!vb) return false;
    auto* out=static_cast<std::uint8_t*>(vb->Lock(0,0,0));
    if (!out) return false;
    for (auto& v:vertices) {
        const gpg::Vector3 p{gpg::LoadX87(v.position.x),gpg::LoadX87(v.position.y),gpg::LoadX87(v.position.z)};
        std::memcpy(out,&p,12);
        std::memcpy(out+12,v.uv,4);
        std::memcpy(out+16,v.uvLight,4);
        PackTerrainAxis(out+20,v.normal);
        PackTerrainAxis(out+28,v.tangent);
        PackTerrainAxis(out+36,v.binormal);
        out+=stride;
    }
    vb->Unlock();
    mIndices=std::move(ib);
    mVertices=std::move(vb);
    mFormat=std::move(format);
    return true;
}
} // namespace Moho
