#pragma once
#include "EntitySet.h"

namespace Moho {
bool EntityWithinMap(const Entity&,float margin,bool fullMap);                 // 0x703700
bool AdjacentSkirts(const Unit*,const Unit*);                                 // 0x703e60
UnitSet AdjacentStructures(const Unit&);                                      // 0x704010
Unit* CurrentStagingPlatform(const Unit&);                                    // 0x705860
} // namespace Moho
