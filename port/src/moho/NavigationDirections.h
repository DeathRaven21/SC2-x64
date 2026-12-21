#pragma once
#include "NavigationWave.h"

namespace Moho {
struct NavigationDirections {
    using Byte=std::uint8_t;
    NavigationDirections()=default;
    NavigationDirections(const NavigationDirections&)=delete;
    NavigationDirections& operator=(const NavigationDirections&)=delete;
    void Resize(SOCellPos goal,unsigned w,unsigned h,SOCellPos origin);        // 0xb56630
    void Resize(SOCellPos goal,SOCellPos low,SOCellPos high);                  // 0xb565f0
    void Build(const NavigationWave&,SOCellPos goal);                          // 0xb57940
    bool Trace(std::vector<SOCellPos>&,SOCellPos start,unsigned limit) const;  // 0xb56b90
    static const char* Name(Byte);                                             // 0xb568c0
    PathGrid grid;
    unsigned id=0;                                                            // +0x0c
    SOCellPos target{};                                                       // +0x10
    Byte flags=0;                                                             // +0x14
    std::vector<Byte> bytes;                                                  // +0x18
};
SOCellPos StepDirection(const PathGrid&,SOCellPos);                           // 0xb56730
} // namespace Moho
