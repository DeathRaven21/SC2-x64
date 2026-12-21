#pragma once
#include "TransformReflect.h"

namespace Moho {
class Entity;
class RMeshBlueprint;

// IDs are process-wide words in the STI payload. UINT_MAX is the failed
// lookup sentinel. Entity mesh resources remain owned by the rules catalog.
unsigned AddOrnament(Entity&,RMeshBlueprint*,int bone,float scale,
                     float extra=0,bool flag=false);                           // 0x75f360
bool RemoveOrnament(Entity&,unsigned id);                                      // 0x75f440
bool OffsetOrnament(Entity&,unsigned id,const gpg::Vector3&);                  // 0x75f4e0
bool RotateOrnament(Entity&,unsigned id,const Quaternionf&);                   // 0x75f580
bool TransformOrnament(Entity&,unsigned id,const VTransform&);                  // 0x75f710
bool ShowOrnament(Entity&,unsigned id,bool enabled);                           // 0x75f7c0, 0x75f830
void SetOrnamentValue(Entity&,unsigned id,float value);                        // 0x75f8a0
gpg::Matrix3 OrnamentAxes(float yaw,float pitch,float roll);                   // 0x780320
} // namespace Moho
