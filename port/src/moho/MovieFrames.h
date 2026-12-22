#pragma once
#include "D3DResources.h"
#include <array>

namespace Moho {
struct SD3DDeviceEvent;

// Decoder destinations, ordered luma then the two half-resolution chroma
// planes. A destination is valid only for the duration of CopyFrame.
struct MoviePlane {
    void* pixels=nullptr;
    std::uint32_t bytes=0,pitch=0;
};
struct MovieFrameSource {
    virtual ~MovieFrameSource()=default;
    virtual void CopyFrame(const std::array<MoviePlane,3>&)=0;
};

class MovieFrames {
public:
    using Sheet=std::shared_ptr<ID3DTextureSheet>;
    bool Create(ID3DDeviceResources&,int width,int height);
    void Clear();
    bool DeviceEvent(const SD3DDeviceEvent&,ID3DDeviceResources*,int width,int height);
    void Upload(ID3DDeviceResources&,MovieFrameSource&);
    Sheet Plane(unsigned index) const { return index<3?mSheets[index]:Sheet{}; }
    bool Received() const { return mReceived; }
    bool Lost() const { return mLost; }
    unsigned FrameIndex() const { return mIndex; }
    void Begin() { mReceived=false; }
private:
    void Blank(ID3DDeviceResources&,unsigned index);
    Sheet mSheets[3],mStaging[3];
    bool mLost=false,mReceived=false;
    unsigned mIndex=0;
};

} // namespace Moho
