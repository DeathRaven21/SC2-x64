#pragma once
#include "DrawBounds.h"
#include <array>

namespace Moho {
void BOX_RegisterReflection();

namespace draw {

struct Segment3f {
    gpg::Vector3 center,direction;
    float extent;
    static Segment3f Between(gpg::Vector3 a,gpg::Vector3 b);                  // 0x651980
};

gpg::AxisAlignedBox LoadBounds(gpg::Vector3 low,gpg::Vector3 high);             // 0x49b9a0
gpg::Sphere LoadSphere(gpg::Vector3 center,float radius);                      // 0x49beb0
Box3f LoadBox(const Box3f&);                                                  // 0x49c310
Segment3f LoadSegment(gpg::Vector3 center,gpg::Vector3 direction,float extent); // 0x49c4a0
const Box3f& InvalidBox();                                                    // 0x49c6e0
std::array<gpg::Vector3,8> Corners(const Box3f&);                              // 0x49ba20
gpg::AxisAlignedBox Enclose(const Box3f&);                                     // 0x49b710
gpg::AxisAlignedBox Enclose(const Box3f&,const Box3f&);                        // 0x49b7a0

} // namespace draw
} // namespace Moho
