#pragma once
#include "frustum.h"
#include "../driverinput_fixture.h"

namespace driverinput {
struct Camera {
    planes32::Pose pose{};
    struct { gpg::Matrix4 projection,view,viewProjection; } matrices{};
    gpg::Matrix4 inverse[3]{};
    U spare=0;
    planes32::Frustum local,world;
    float lod=1;
    gpg::Vector4 width{},scaled{},pixel{};
    struct Point { float x,y; } origin{},size{};
    U tail=0;
};
static_assert(sizeof(Camera)==0x568);
} // namespace driverinput
