#pragma once
#include "CommandList.h"
#include "gpg/Geometry.h"

namespace Moho {
class CPlatoon;
struct EntityCategory;
CUnitCommandList LoadPlatoonTransports(CPlatoon&,const EntityCategory&);      // 0x846af0
CUnitCommandList UnloadPlatoonTransports(CPlatoon&,gpg::Vector3);              // 0x903410
void ReturnPlatoonTransports(CPlatoon&,gpg::Vector3);                         // 0x907aa0
} // namespace Moho
