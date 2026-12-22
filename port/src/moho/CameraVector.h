#pragma once
#include "Camera.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <utility>
#include <vector>

namespace Moho {
// The registry holds 4-byte camera pointers on x86. Take the incoming
// value before shifting the suffix or replacing the old allocation.
template<class T>
inline void InsertCameraEntry(std::vector<T>& cameras,std::size_t at,T value) { // 0x9c7b00
    if (cameras.size()==cameras.capacity())
        cameras.reserve(SimVectorAppendCapacity<4>(cameras.size()));
    cameras.insert(cameras.begin()+at,std::move(value));
}

// 0x870b20 and 0x8704a0 preserve the matrix bits. The pose, LOD and
// viewport fields pass through the x87 registers on both copy paths.
inline void LoadCameraFields(draw::Camera& camera) {
    camera.pose=draw::Pose::Load(camera.pose);
    camera.lod=gpg::LoadX87(camera.lod);
    camera.width=draw::LoadVector(camera.width);
    camera.scaled=draw::LoadVector(camera.scaled);
    camera.pixel=draw::LoadVector(camera.pixel);
    camera.origin={gpg::LoadX87(camera.origin.x),gpg::LoadX87(camera.origin.y)};
    camera.size={gpg::LoadX87(camera.size.x),gpg::LoadX87(camera.size.y)};
}

inline void CopyCameraViews(std::vector<draw::Camera>& out,
                            const std::vector<draw::Camera>& in) {             // 0x86e2e0, 0x9c5b00
    if (&out==&in) return;
    SimVectorCount<0x568>(in.size());
    out=in;
    for (auto& camera:out) LoadCameraFields(camera);
}

inline draw::Camera& InsertCameraView(std::vector<draw::Camera>& views,std::size_t at,
                                      draw::Camera view) {                    // 0x9c6810, 0x9c71f0
    LoadCameraFields(view);
    if (views.size()==views.capacity())
        views.reserve(SimVectorAppendCapacity<0x568>(views.size()));
    return *views.insert(views.begin()+at,std::move(view));
}
} // namespace Moho
