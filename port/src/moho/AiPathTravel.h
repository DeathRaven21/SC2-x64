#pragma once
#include "AiPathSpline.h"

namespace Moho {
class Unit;
void BuildTravelPath(CAiPathSpline&,const Unit&,gpg::Vector3 goal,EPathType,bool restart); // 0x66ee10
} // namespace Moho