#pragma once
#include "campaignlaunch_fixture.h"

namespace summarylaunch {
using campaignlaunch::Case;
using campaignlaunch::Check;
using campaignlaunch::U;
inline void Hide() { std::printf(" hide"); }
inline void Focus(bool visible,bool nav,bool playing) {
    std::printf(" focus%d%d%d",visible,nav,playing);
}
inline void Close(bool force) { std::printf(" close%d",force); }
inline void Session(bool valid,bool present) { std::printf(" session%d%d",valid,present); }
} // namespace summarylaunch
