#include "ScmResource.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/MeshFormatter.h"
#include <cstring>

namespace Moho {
using namespace gpg::gal;

bool RScmResource::Upload(bool createBuffers) {                                // 0x5d8540
    if (mUploaded) return true;
    auto* device=Device::GetInstance();
    if (!device || !mBytes.mBegin) return false;
    const auto* formatter=MeshFormatter::Select(mInfluences);                  // 0x5d7ec0
    if (!formatter) return false;
    auto format=formatter->Format();
    auto instanced=formatter->FormatWithStream2();
    if (createBuffers) {
        const auto& h=mHeader;
        unsigned stride=formatter->Stride(0);
        if (!stride || h.vertices>UINT32_MAX/stride || h.indices>UINT32_MAX/2) return false;
        auto vb=device->CreateVertexBuffer(VertexBufferContext(2,h.vertices,stride,1));
        if (!vb) return false;
        auto* dest=static_cast<char*>(vb->Lock(0,0,0));
        if (!dest) return false;

        // Initialize already records the first appearance of each weighted bone.
        std::array<std::uint8_t,256> remap{};
        for (unsigned i=0;i<mUsedBones.size();++i) remap[mUsedBones[i]]=std::uint8_t(i);
        // The same record is reused. Inactive lanes retain their previous
        // index. Use zero before first use instead of uninitialized stack data.
        MeshVertex packed{};                                                  // 0x5d8440
        for (unsigned i=0;i<h.vertices;++i,dest+=stride) {
            auto v=Vertex(i);
            auto weights=Weights(i);
            packed.position=v.position;
            for (unsigned k=0;k<4;++k) {
                packed.blendWeights[k]=weights[k];
                if (weights[k]) packed.blendIndices[k]=remap[v.bones[k]];
            }
            packed.normal=v.normal;
            packed.tangent=v.tangent;
            packed.binormal=v.binormal;
            packed.uv[0]=v.uv[0];
            packed.uv[1]=v.uv[1];
            formatter->Pack(0,dest,packed);
        }
        vb->Unlock();

        auto ib=device->CreateIndexBuffer(IndexBufferContext(h.indices));      // 0x5d7db0
        if (!ib) return false;
        void* triangles=ib->Lock(0,0,0);
        if (!triangles) return false;
        std::memcpy(triangles,Indices(),2*h.indices);
        ib->Unlock();
        mVertexBuffer=std::move(vb);
        mIndexBuffer=std::move(ib);
    }
    mFormat=std::move(format);
    mFormatWithStream2=std::move(instanced);
    DiscardImage();
    return true;
}

void RScmResource::DiscardImage() {                                            // 0x5d8570
    mBytes={};                                                                // 0x5d8b20
    mUploaded=true;
}
} // namespace Moho
