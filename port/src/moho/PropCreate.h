#pragma once
#include "TransformReflect.h"

namespace Moho {
class Prop;
class RPropBlueprint;
class Sim;
class SimArmy;

int ActivePropInstances();                                                    // 0x807da0
// Active props belong to the same spawn service as units and projectiles.
Prop* CreateProp(Sim&,RPropBlueprint*,const VTransform&,float scale,bool flag,
                 SimArmy* army=nullptr);                                      // 0x8088a0
Prop* CreateProp(Sim&,const char* name,const VTransform&,float scale,bool flag,
                 SimArmy* army=nullptr);                                      // 0x808920
} // namespace Moho
