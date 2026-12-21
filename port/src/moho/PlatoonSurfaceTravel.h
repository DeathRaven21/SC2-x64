#pragma once
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class CPlatoon;
class PlatoonTask;

bool TryPlatoonGate(PlatoonTask&,const std::vector<gpg::Vector3>& route);      // 0x8ef9e0
bool TryPlatoonLift(PlatoonTask&,const std::vector<gpg::Vector3>& route);      // 0x8efbd0
void DrawPlatoonCircle(CPlatoon&,const gpg::Vector3&,float radius);            // 0x8f2ec0
} // namespace Moho
