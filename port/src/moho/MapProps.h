#pragma once
#include "SimSession.h"

namespace gpg { class Stream; }
namespace Moho {
class CBackgroundTaskControl;
struct MapSection;
inline int WLD_IgnorePropsWhenLoading=0;                                      // 0x18ca638
bool IgnoreMapProp(unsigned index);                                           // 0xa865e0
bool ReadMapProps(const MapSection&,std::vector<SimInitialProp>&);             // 0xa86620
bool ReadMapProps(gpg::Stream&,std::vector<SimInitialProp>&,CBackgroundTaskControl&); // 0xa868d0
bool WriteMapProps(gpg::Stream&,const std::vector<SimInitialProp>&);            // 0xa86f90
} // namespace Moho
