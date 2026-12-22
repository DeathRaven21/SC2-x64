#pragma once

namespace Moho {
// Console writes and script queries share the same two process-wide flags.
struct MauiInputSettings {
    inline static bool disableMouseEvents=false;                               // 0x18ca543
    inline static bool autoAppendMode=false;                                   // 0x18ca544
};
} // namespace Moho
