#include "QuadBuffers.h"
#include "D3DDevice.h"
#include "TextureVertex.h"

namespace Moho {

ID3DIndexSheet* QuadBuffers::Indices(ID3DDeviceResources& resources) { // 0x441500
    if (mIndices) return mIndices.get();
    mIndices.reset(resources.CreateIndexSheet(0,6*MaxQuads));
    if (!mIndices) return nullptr;
    const auto count=mIndices->GetCount();
    if (count<6*MaxQuads) {
        mIndices.reset();
        return nullptr;
    }
    auto* dest=static_cast<std::uint16_t*>(mIndices->Lock(0,count,true,false));
    if (!dest) {
        mIndices.reset();
        return nullptr;
    }
    for (unsigned i=0;i<MaxQuads;++i) {
        const auto first=4*i;
        for (unsigned delta : {0u,1u,2u,0u,2u,3u}) *dest++=std::uint16_t(first+delta);
    }
    mIndices->Unlock();
    return mIndices.get();
}

ID3DVertexStream* QuadBuffers::Coordinates(ID3DDeviceResources& resources,
                                           ID3DVertexFormat& format) { // 0x4413d0
    if (format.GetStreamCount()<2 || format.GetStride(1)!=sizeof(TextureUV)) return nullptr;
    if (mCoordinates) return mCoordinates.get();
    mCoordinates.reset(resources.CreateVertexStream(0,1,4*MaxQuads,&format));
    if (!mCoordinates) return nullptr;
    // 0x4413d0 passes a count of quads. The driver lock is in vertices,
    // so reserve the complete range before writing all four UVs per quad.
    auto* dest=static_cast<TextureUV*>(mCoordinates->Lock(0,4*MaxQuads,false,false));
    if (!dest) {
        mCoordinates.reset();
        return nullptr;
    }
    for (unsigned i=0;i<MaxQuads;++i) {
        *dest++={0,0};
        *dest++={1,0};
        *dest++={1,1};
        *dest++={0,1};
    }
    mCoordinates->Unlock();
    return mCoordinates.get();
}

std::unique_ptr<ID3DVertexSheet> QuadBuffers::CreateVertices(ID3DDeviceResources& resources,
                                                            unsigned count) { // 0x441480
    auto* format=resources.GetVertexFormat(1);
    if (!format || format->GetStride(0)!=sizeof(gpg::Vector3)) return {};
    ID3DVertexStream* streams[]{nullptr,Coordinates(resources,*format)};
    if (!streams[1]) return {};
    return std::unique_ptr<ID3DVertexSheet>(resources.CreateVertexSheet(1,count,format,streams));
}

bool QuadBatch::Initialize(ID3DDeviceResources& resources,unsigned maxQuads) { // 0x4410a0
    if (mVertices) return true;
    if (maxQuads>QuadBuffers::MaxQuads) return false;
    mCapacity=maxQuads;
    mVertices=mBuffers.CreateVertices(resources,4*maxQuads);
    if (!mVertices || !mBuffers.Indices(resources)) {
        mVertices.reset();
        return false;
    }
    return true;
}

bool QuadBatch::Lock() { // 0x441110
    if (mCursor || !mVertices) return false;
    auto* stream=mVertices->GetStream(0);
    if (!stream) return false;
    mCursor=static_cast<gpg::Vector3*>(stream->Lock(0,4*mCapacity,true,true));
    mCount=0;
    return mCursor!=nullptr;
}

void QuadBatch::Unlock() { // 0x441140
    if (mCursor) {
        mVertices->GetStream(0)->Unlock();
        mCursor=nullptr;
    }
}

bool QuadBatch::Push(const gpg::Vector3& first,const gpg::Vector3& second,gpg::Vector3 offset) { // 0x441170
    if (!mCursor || mCount>=mCapacity) return false;
    *mCursor++={first.x+offset.x,second.y+offset.y,first.z+offset.z};
    *mCursor++={second.x+offset.x,second.y+offset.y,first.z+offset.z};
    *mCursor++={second.x+offset.x,first.y+offset.y,second.z+offset.z};
    *mCursor++={first.x+offset.x,first.y+offset.y,second.z+offset.z};
    ++mCount;
    return true;
}

bool QuadBatch::Push(const gpg::Vector3 (&corners)[4]) { // 0x441260
    if (!mCursor || mCount>=mCapacity) return false;
    // The original x87 loads quiet signaling NaNs on each copied float.
    for (auto v : corners) *mCursor++=TextureVertex(v,0,{0,0}).position;
    ++mCount;
    return true;
}

bool QuadBatch::Draw(CD3DDevice& device,unsigned count) { // 0x441350
    Unlock();
    if (!mVertices || !mBuffers.mIndices || count>mCapacity) return false;
    return device.DrawIndexed({mVertices.get(),0,0,4*count-1},{mBuffers.mIndices.get(),0,6*count},4);
}

} // namespace Moho
