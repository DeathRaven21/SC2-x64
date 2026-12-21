#pragma once
#include "../src/moho/DispatchMap.h"
#include "blueprint_types.h"
#include "dispatchmap_fixture.h"

namespace dispatch64 {
using namespace Moho;
using namespace gpg;
using dispatchmap::Check;
struct Task : CCommandTask {
    int Execute() override { return 1; }
};
inline void InitMap() {
    DISPATCH_RegisterMap();
    SER_RunHelpers();
    RTYPE_Register(&typeid(Task),RTYPE_Of<CCommandTask>());
    Check(RTYPE_Of<DispatchMap>());
}
} // namespace dispatch64
