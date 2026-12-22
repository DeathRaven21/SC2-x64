#pragma once
#include <string>

namespace Moho {
// Inputs copied into the frontend's game settings. The suffixes preserve
// the byte offsets of the original 0x5c-byte record.
struct FrontendSessionArgs {                                                   // 0xc49da0, 0xc4b3f0
    std::string mUnknown00,mUnknown1C,mUnknown38;
    bool mUnknown54=false,mUnknown55=false,mUnknown56=false,mUnknown57=false;
    unsigned mUnknown58=0;
};
} // namespace Moho