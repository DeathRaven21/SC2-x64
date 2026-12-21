#pragma once
#include "EntityAttach.h"

namespace Moho {
class Unit;
bool AttachUnit(Unit& child,Entity& parent,int parentBone,int childBone,
                const VTransform& offset);                                    // 0x79ea80
bool DetachUnit(Unit& child,Entity& parent,bool grounded=false,
                bool preserve=false);                                         // 0x79eaf0
} // namespace Moho
