#pragma once
#include "SimulationCoords.h"
#include <vector>

namespace Moho {
class Unit;
class Sim;
class PathObstacles;
class NavigationPaths;

// Borrowed rectangular byte grids used during move, jump and teleport checks.
// A view requires width*height bytes in row-major order.
struct PathGrid {
    std::uint16_t width=0,height=0;
    SOCellPos origin{};
    const std::uint8_t* data=nullptr;

    bool ContainsLocal(SOCellPos p) const {                                    // 0xb54b00
        return p.x>=0 && p.z>=0 && p.x<width && p.z<height;
    }
    bool ContainsInterior(SOCellPos p) const {                                 // 0xb54b40
        return p.x>=1 && p.z>=1 && p.x<=int(width)-2 && p.z<=int(height)-2;
    }
    bool Blocked(SOCellPos start,SOCellPos end) const;                       // 0xb55d50
    bool Contains(SOCellPos) const;                                          // 0xb54b80
    std::uint8_t At(SOCellPos) const;                                        // 0x700e40
    // A few navigation operations use flat array offsets, including steps
    // across a row boundary. Outside the storage use an empty cell.
    std::uint8_t LinearAt(SOCellPos p) const {
        auto index=std::int64_t(p.z-origin.z)*width+(p.x-origin.x);
        return data && index>=0 && index<std::int64_t(width)*height ? data[index]:0;
    }
    bool Passable(SOCellPos p) const { return At(p)!=0xff; }                 // 0x83a9d0
};

struct PathGrids {
    std::vector<const PathGrid*> regions,costs;
    PathObstacles* obstacles=nullptr;                                        // borrowed
    NavigationPaths* service=nullptr;                                        // owning service, if live
    const PathGrid* Regions(EPathMoveType) const;                            // 0xb4c790
    const PathGrid* Costs(EPathMoveType) const;                              // 0xb4c610
};

// User-side target edits also check the active path grids.
bool PathConnected(const PathGrids*,EPathMoveType,SOCellPos from,SOCellPos to);
bool PathAllowed(const PathGrids*,int x,int z,EPathMoveType,std::uint8_t limit);
bool PathConnected(const Sim&,EPathMoveType,SOCellPos from,SOCellPos to);     // 0x83b070
bool PathClearForBuild(const PathGrids*,bool waterChecks,gpg::Rect2i,bool water);
bool PathClearForBuild(const Sim&,gpg::Rect2i,bool water);                     // 0x83b210
bool PathWater(const Sim&,int x,int z);                                      // 0x83b180
bool PathAllowed(const Sim&,int x,int z,EPathMoveType,std::uint8_t limit);    // 0x83af50
bool PathAllowed(const Sim&,int x,int z,const Unit&,std::uint8_t limit);     // 0x83aff0
} // namespace Moho
