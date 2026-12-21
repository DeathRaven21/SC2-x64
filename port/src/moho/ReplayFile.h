#pragma once
#include "LaunchInfo.h"
#include "gpg/Stream.h"

namespace Moho {
// The command stream follows the seed immediately. The launch contains the
// scenario and player tables as binary LuaTransfer strings, not map data.
struct ReplayHeader {
    std::string mName;
    std::unique_ptr<LaunchInfoNew> mInfo;
    BVIntSet mSources;
};

// PC format used by the supplied v1.26 build. The caller owns the stream.
bool WriteReplayHeader(gpg::Stream&,const std::string&,const LaunchInfoNew&);
bool ReadReplayHeader(gpg::Stream&,ReplayHeader&);
} // namespace Moho
