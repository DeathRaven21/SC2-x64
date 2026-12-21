#pragma once
#include "SimSession.h"

namespace Moho {
struct MapSection;
inline int WLD_IgnorePropsWhenLoading=0;                                      // 0x18ca638
bool IgnoreMapProp(unsigned index);                                           // 0xa865e0
bool ReadMapProps(const MapSection&,std::vector<SimInitialProp>&);             // 0xa86620
} // namespace Moho
