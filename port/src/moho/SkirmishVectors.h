#pragma once
#include "SkirmishTypes.h"

namespace Moho {
using SkirmishConditions=std::vector<std::vector<RAiSkirmishCondition>>;
using SkirmishFactoryPlatoons=std::vector<std::vector<RSkirmishFactoryPlatoon>>;

void SKIRMISH_RegisterVectors();
} // namespace Moho
