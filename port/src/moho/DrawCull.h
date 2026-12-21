#pragma once
#include "DrawBounds.h"

namespace Moho::draw {

bool Visible(const Frustum&,const Box3f&);                                    // 0x49a820
bool Visible(const Frustum&,const gpg::Sphere&);                               // 0x49aa80
bool Visible(const Frustum&,const gpg::Sphere&,gpg::Vector3 motion);           // 0x49aaf0
bool Visible(const Frustum&,const gpg::AxisAlignedBox&);                       // 0x49ac00
bool Cull(const Frustum&,const gpg::AxisAlignedBox&,uint32_t& activePlanes);   // 0x49ac90
bool Visible(const Frustum&,const gpg::AxisAlignedBox&,uint32_t activePlanes); // 0x49adc0

// These tests use the origin and direction. Only ClipRay updates the
// supplied minimum and maximum.
gpg::Vector3 IntersectLine(const Frustum&,const Ray&,Point2* times=nullptr);    // 0x49ae70
gpg::Vector3 IntersectRay(const Frustum&,const Ray&,Point2* times=nullptr);     // 0x49b090
bool IntersectsLine(const Frustum&,const Ray&);                                 // 0x49b2a0
bool IntersectsRay(const Frustum&,const Ray&);                                  // 0x49b3e0
bool ClipRay(Ray&,const gpg::AxisAlignedBox&);                                 // 0x49b550

} // namespace Moho::draw
