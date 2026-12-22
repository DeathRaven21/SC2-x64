#include "MovieFrames.h"
#include "D3DDeviceHost.h"
#include <cstring>
#include <limits>

namespace Moho {
namespace {
std::uint32_t Bytes(std::uint32_t pitch,float height) {
    auto bytes=static_cast<long double>(pitch)*height;
    return bytes>0 && bytes<=std::numeric_limits<std::uint32_t>::max() ? std::uint32_t(bytes) : 0;
}
} // namespace

void MovieFrames::Blank(ID3DDeviceResources& resources,unsigned plane) {
    auto& staging=*mStaging[plane];
    auto size=staging.GetSize();
    std::uint32_t pitch;
    void* pixels;
    if (staging.Lock(pitch,pixels)) {
        if (pixels) std::memset(pixels,plane ? 128 : 16,Bytes(pitch,size.y));
        staging.Unlock();
    }
    resources.UpdateTexture(mStaging[plane],mSheets[plane]);
}

bool MovieFrames::Create(ID3DDeviceResources& resources,int width,int height) { // 0xa71f50
    for (unsigned i=0;i<3;++i) {
        auto w=i ? width/2 : width;
        auto h=i ? height/2 : height;
        mSheets[i]=resources.CreateTextureWithUsage(w,h,5,2,false);
        if (!mSheets[i] || !mSheets[i]->GetTexture()) return false;
        mStaging[i]=resources.CreateTextureWithUsage(w,h,5,3,false);
        if (!mStaging[i] || !mStaging[i]->GetTexture()) return false;
        Blank(resources,i);
    }
    return true;
}

void MovieFrames::Clear() {
    for (unsigned i=0;i<3;++i) {
        mStaging[i].reset();
        mSheets[i].reset();
    }
}

bool MovieFrames::DeviceEvent(const SD3DDeviceEvent& event,ID3DDeviceResources* resources,
                              int width,int height) { // 0xa72fe0
    if (event.type==SD3DDeviceEvent::Lost) {
        Clear();
        mLost=true;
    } else if (event.type==SD3DDeviceEvent::Created) {
        mLost=false;
        if (!resources || !Create(*resources,width,height)) return false;
        // The reset path blanks all sheets again after creating the last pair.
        for (unsigned i=0;i<3;++i) Blank(*resources,i);
    }
    return true;
}

void MovieFrames::Upload(ID3DDeviceResources& resources,MovieFrameSource& source) { // 0xa72cc0
    for (auto& sheet:mStaging) if (!sheet) return;
    mIndex=(mIndex+1)%3;
    mReceived=true;
    std::array<MoviePlane,3> dest{};
    for (unsigned i=0;i<3;++i) {
        auto& plane=dest[i];
        if (mStaging[i]->Lock(plane.pitch,plane.pixels))
            plane.bytes=Bytes(plane.pitch,mStaging[i]->GetSize().y);
        else plane={};
    }
    source.CopyFrame(dest);
    // The original attempts all unlocks, including unsuccessful locks, in VUY order.
    for (unsigned i=3;i--;) mStaging[i]->Unlock();
    for (unsigned i=3;i--;) resources.UpdateTexture(mStaging[i],mSheets[i]);
}
} // namespace Moho
