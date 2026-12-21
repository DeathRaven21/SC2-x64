#pragma once
#include "SimulationCoords.h"
#include <vector>

namespace Moho {
struct SMassInfo {
    SCoordsVec2 position;
    float score;
    bool operator<(const SMassInfo& other) const { return score<other.score; } // 0x63dcf0
};
static_assert(sizeof(SMassInfo)==12);

using MassList=std::vector<SMassInfo>;
void SortMassInfo(MassList& values,int budget);                               // 0x64fea0
inline void SortMassInfo(MassList& values) { SortMassInfo(values,int(values.size())); }
void MASSINFO_RegisterReflection();
} // namespace Moho
