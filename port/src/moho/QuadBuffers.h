#pragma once
#include "D3DResources.h"

namespace Moho {

class CD3DDevice;

// Shared unit-square texture coordinates and indices for 16,384 quads.
class QuadBuffers {
public:
    static constexpr unsigned MaxQuads=16384;
    static QuadBuffers& Get() {
        static QuadBuffers buffers;
        return buffers;
    }
    void ResetIndices(std::unique_ptr<ID3DIndexSheet> sheet={}) {                // 0x4415e0
        mIndices=std::move(sheet);
    }
    ID3DIndexSheet* Indices(ID3DDeviceResources& resources);                      // 0x441500
    ID3DVertexStream* Coordinates(ID3DDeviceResources& resources,ID3DVertexFormat& format);
    std::unique_ptr<ID3DVertexSheet> CreateVertices(ID3DDeviceResources&,unsigned count);

private:
    friend class QuadBatch;
    std::unique_ptr<ID3DVertexStream> mCoordinates;                               // 0x18ccb00
    std::unique_ptr<ID3DIndexSheet> mIndices;                                    // 0x18ccb04
};

class QuadBatch {
public:
    explicit QuadBatch(QuadBuffers& buffers=QuadBuffers::Get()) : mBuffers(buffers) {}
    ~QuadBatch() { Unlock(); }                                                   // 0x4410d0
    bool Initialize(ID3DDeviceResources&,unsigned maxQuads);
    bool Lock();
    void Unlock();
    bool Push(const gpg::Vector3& first,const gpg::Vector3& second,gpg::Vector3 offset);
    bool Push(const gpg::Vector3 (&corners)[4]);
    bool Draw(CD3DDevice&,unsigned count);
    bool Draw(CD3DDevice& device) { return Draw(device,mCount); }
    unsigned Count() const { return mCount; }

private:
    QuadBuffers& mBuffers;
    std::unique_ptr<ID3DVertexSheet> mVertices;
    unsigned mCapacity=0,mCount=0;
    gpg::Vector3* mCursor=nullptr;
};

} // namespace Moho
