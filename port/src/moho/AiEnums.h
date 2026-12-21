#pragma once

namespace Moho {
// The registry skips value 3. Preserve the numeric gap for script arguments.
enum ECompareType : int {
    COMPARE_Closest=0,
    COMPARE_Furthest=1,
    COMPARE_HighestValue=2,
    COMPARE_LeastDefended=4,
    COMPARE_Weakest=5
};
void AI_RegisterEnums();
} // namespace Moho
