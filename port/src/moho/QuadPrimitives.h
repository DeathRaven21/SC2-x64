#pragma once
#include "DebugDraw.h"
#include "PrimitiveBatch.h"
#include "gpg/Rect.h"

namespace Moho::draw {

void DrawClippedQuad(PrimitiveBatch&,gpg::Rect2f rect,gpg::Rect2f uv,gpg::Rect2f clip,
                     std::uint32_t color);                                        // 0x45adb0
void DrawTiledQuad(PrimitiveBatch&,gpg::Rect2f rect,gpg::Rect2f uv,gpg::Rect2f clip,
                   std::uint32_t color);                                          // 0x45b0f0
void RotatePoint(gpg::Vector3&,Point2 pivot,float angle);                         // 0x45b420
void DrawRotatedQuad(PrimitiveBatch&,gpg::Rect2f rect,gpg::Rect2f uv,gpg::Rect2f clip,
                     std::uint32_t color,Point2 pivot,float angle,
                     Point2 uvPivot,float uvAngle);                               // 0x45b4a0
void DrawRotatedQuad(PrimitiveBatch&,gpg::Rect2f rect,gpg::Rect2f uv,gpg::Rect2f clip,
                     std::uint32_t color,Point2 pivot,float angle);               // 0x45bfd0

void DrawQuadBorder(PrimitiveBatch&,gpg::Vector3 origin,gpg::Vector3 x,gpg::Vector3 y,
                    std::uint32_t color,float thickness,const HeightField* terrain,
                    float minHeight,float maxDifference);                        // 0x45c670
void DrawEllipseBand(PrimitiveBatch&,gpg::Vector3 center,gpg::Vector3 outerX,
                     gpg::Vector3 outerY,gpg::Vector3 innerX,gpg::Vector3 innerY,
                     std::uint32_t color,unsigned segments,float sweep);          // 0x45d100
void DrawCircleBand(PrimitiveBatch&,gpg::Vector3 center,gpg::Vector3 normal,
                    float radius);                                               // 0x45d520

} // namespace Moho::draw
