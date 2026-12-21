#pragma once
#include "gpg/Collision.h"

namespace Moho::draw {
gpg::Vector3 UnitCross(gpg::Vector3,gpg::Vector3);                             // 0x4a1060
gpg::Plane PlaneThrough(gpg::Vector3 origin,gpg::Vector3 a,gpg::Vector3 b);   // 0x4a0e00
} // namespace Moho::draw
