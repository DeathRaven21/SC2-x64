#pragma once
#include "navigation_agent.h"
namespace nav32 {
struct DirectionGrid {
    std::uint16_t w,h;
    U count,origin;
    U unknown[3]{};
    const B* directions;
    U owner[3]{P(this),100};
    DirectionGrid(int width,int height,const B* data,U start)
        : w(width),h(height),count(w*h),origin(start),directions(data) { unknown[2]=2; }
};
} // namespace nav32
