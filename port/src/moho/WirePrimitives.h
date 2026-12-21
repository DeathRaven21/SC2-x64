#pragma once
#include "DebugDraw.h"
#include "PrimitiveBatch.h"

namespace Moho::draw {

// 0x1098220 initializes 0x15a05c0 through the scalar-first constructor at 0x490160.
inline constexpr Rotation IdentityRotation{1,0,0,0};

void DrawWireEllipse(PrimitiveBatch&,gpg::Vector3 center,gpg::Vector3 x,gpg::Vector3 y); // 0x459af0
void DrawWireCircle(PrimitiveBatch&,gpg::Vector3 center,gpg::Vector3 normal,float radius); // 0x459ec0
void DrawWireSphere(PrimitiveBatch&,gpg::Vector3 center,float radius);             // 0x459fa0
void DrawAxes(PrimitiveBatch&,gpg::Vector3 center,const Rotation&,float length);   // 0x45a190
void DrawAxes(PrimitiveBatch&,const gpg::Matrix4&,float length);                  // 0x45a3d0
void DrawWireBox(PrimitiveBatch&,const DebugDraw::Box&,std::uint32_t color);      // 0x45a620
void DrawWireQuad(PrimitiveBatch&,gpg::Vector3 origin,gpg::Vector3 x,gpg::Vector3 y,
                  std::uint32_t color);                                          // 0x45ac30

} // namespace Moho::draw
