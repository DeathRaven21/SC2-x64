#pragma once

namespace Moho::draw {
struct DebugDraw;
struct UnitQueue;

void DrawModelBones(const UnitQueue&,DebugDraw&,bool names);                  // 0x9e2220
void DrawBoneBounds(const UnitQueue&,DebugDraw&);                             // 0x9e22b0
void DrawAnimationLabels(const UnitQueue&,DebugDraw&);                        // 0x9e2330
void DrawModelAxes(const UnitQueue&,DebugDraw&);                              // 0x9e23b0
void DrawAnimationList(const UnitQueue&,DebugDraw&);                          // 0x9e24a0
} // namespace Moho::draw