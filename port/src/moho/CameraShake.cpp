#include "CameraShake.h"
#include "DrawMath.h"
#include "SharedRandom.h"
#include "SimFrame.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho {
namespace {
// Both the assignment loop and the placement copy load all seven floats
// through x87, including the tail that grows into unused vector storage.
CameraShake CopyShake(const CameraShake& event) {                              // 0x88cf20, 0x88e510
    const auto& pos=event.mPosition;
    return {{gpg::LoadX87(pos.x),gpg::LoadX87(pos.y),gpg::LoadX87(pos.z)},
            gpg::LoadX87(event.mRadius),gpg::LoadX87(event.mMax),gpg::LoadX87(event.mMin),
            gpg::LoadX87(event.mDuration)};
}
} // namespace

void AssignCameraShakes(std::vector<CameraShake>& dst,const std::vector<CameraShake>& src) {
    if (&dst==&src) return;
    const auto n=SimVectorCount<28>(src.size());
    if (n>dst.capacity()) {
        std::vector<CameraShake>{}.swap(dst);
        dst.reserve(n);
    }
    dst.resize(n);
    std::transform(src.begin(),src.end(),dst.begin(),CopyShake);
}

std::vector<CameraShake> CopyCameraShakes(const std::vector<CameraShake>& src) {
    std::vector<CameraShake> dst;
    AssignCameraShakes(dst,src);
    return dst;
}

void CameraShakeState::Apply(const SimFrame& frame) {
    for (const auto& event:frame.mCameraShakes) Start(event);
}

void CameraShakeState::Start(const CameraShake& event) {
    if (!enabled || (elapsed<source.mDuration && event.mMax<=source.mMax)) return;
    source=CopyShake(event);
    elapsed=0;
}

void CameraShakeState::Advance(float seconds) {
    elapsed=std::min(source.mDuration,elapsed+seconds);
    sign=-sign;
}

float CameraShakeState::Strength(gpg::Vector3 focus) const {
    if (elapsed>=source.mDuration) return 0;
    auto delta=source.mPosition-focus;
    float falloff=std::min(1.f,float(draw::Length(delta)/source.mRadius));
    return (1-elapsed/source.mDuration)*(1-falloff);
}

gpg::Vector3 CameraShakeState::Offset(gpg::Vector3 focus,SharedRandom* random) const {
    if (elapsed>=source.mDuration) return {};
    auto& rng=random?*random:SharedRandom::Get();
    auto axis=source.mPosition-focus;
    axis.y=0;
    const auto distance=draw::Normalize(axis);
    if (distance<10) {
        axis={rng.Range(-1,1),0,rng.Range(-1,1)};
        draw::Normalize(axis);
    }
    const float t=std::min(1.f,float(distance)/source.mRadius);
    const float amplitude=(1-elapsed/source.mDuration)*(source.mMax+t*(source.mMin-source.mMax));
    const float radial=float(double(rng.Next())*amplitude*0x1p-32)*sign*.5f;
    const float side=rng.Range(-amplitude,amplitude)*.25f;
    // Keep the two vertical products so negative zero follows the original draw math.
    return {(axis.x*radial+axis.z*side)*scale,(axis.y*radial+0.f*side)*scale,
            (axis.z*radial-axis.x*side)*scale};
}
} // namespace Moho
