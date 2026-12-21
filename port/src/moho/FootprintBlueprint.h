#pragma once
#include "SimulationCoords.h"
#include <list>
#include <string>

namespace Moho {
enum EFootprintFlags : int { FPFLAG_None=0, FPFLAG_IgnoreStructures=1 };

struct SNamedFootprint : SFootprint {
    std::string mName;
    int mIndex=-1;
    SNamedFootprint() : SFootprint{} {}                                         // 0x566ac5
};

struct LuaBinding;
struct SRuleFootprintsBlueprint {
    static const LuaBinding& Binding();                                         // 0x5acf10
    const SNamedFootprint* Closest(const SFootprint&) const;                    // 0x5b5b30
    std::list<SNamedFootprint> mFootprints;
};

void FOOTPRINT_RegisterReflection();
} // namespace Moho
