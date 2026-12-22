#pragma once
#include "CommandPath.h"

namespace Moho {
// The direction table at 0x152b278 runs clockwise from negative Z.
SCoordsVec2 PathDirection(unsigned);                                         // 0..15
double NormalizePathDirection(SCoordsVec2&);                                  // 0x730190

class PathSearch {
public:
    explicit PathSearch(const PathGrid& grid) : mGrid(grid) {}
    bool LowerCost(SOCellPos& out,SOCellPos cell) const;                       // 0xb559d0
    unsigned CardinalIndex(unsigned index) const;                             // 0xb55790
    bool Cardinal(SOCellPos& out,SOCellPos cell) const;                        // 0xb55920
    unsigned LowerDirection(SOCellPos cell) const;                            // 0xb55a40
    bool Nearest(SOCellPos& out,SOCellPos low,SOCellPos high,SOCellPos source,
                 std::uint8_t limit) const;                                   // 0xb55b40
    bool Nearest(SOCellPos& out,SOCellPos point,SOCellPos source,
                 std::uint8_t limit,unsigned span) const;                     // 0xb55ae0

    bool BeforeBlock(SOCellPos& out,SOCellPos a,SOCellPos b,std::uint8_t limit) const; // 0xb55f00
    bool BeforeBlock(SOCellPos& out,SOCellPos a,unsigned direction,float distance) const; // 0xb55e20
    bool FirstOpen(SOCellPos& out,SOCellPos a,SOCellPos b,std::uint8_t limit) const; // 0xb56030
    bool FirstOpen(SOCellPos& out,SOCellPos a,unsigned direction,float distance) const; // 0xb55e90
    bool LineBlocked(SOCellPos a,SOCellPos b,std::uint8_t limit,
                     unsigned length,unsigned skip) const;                    // 0xb56160

    bool Adjust(SOCellPos& cell,SOCellPos source,std::uint8_t limit,unsigned span) const; // 0xb56260
    bool AdjustPair(SOCellPos& a,SOCellPos& b,std::uint8_t limit,unsigned span) const; // 0xb56350
    bool Redirect(SOCellPos& cell,SOCellPos source,SOCellPos low,SOCellPos high,
                  std::uint8_t limit,unsigned span) const;                    // 0xb563a0
    bool MoveOutside(SOCellPos& cell,SOCellPos center,SOCellPos low,SOCellPos high,
                     std::uint8_t limit,unsigned span) const;                 // 0xb56440
    // Region grids reserve byte 255 for blocked cells. A requested
    // region of 255 accepts any other byte.
    bool RegionNeighbor(SOCellPos& out,SOCellPos,std::uint8_t region,bool diagonal) const; // 0xb58480, 0xb58520
    bool RegionOnLine(SOCellPos& out,SOCellPos a,SOCellPos b,std::uint8_t region,unsigned skip) const; // 0xb58620
    bool NearestRegion(SOCellPos& out,SOCellPos low,SOCellPos high,SOCellPos source,
                       std::uint8_t region,std::uint8_t exclude) const;          // 0xb587d0
    bool NearestRegion(SOCellPos& out,SOCellPos point,SOCellPos source,
                       std::uint8_t region,std::uint8_t exclude,unsigned span) const; // 0xb58770
    bool AdjustRegion(SOCellPos& cell,SOCellPos source,unsigned span) const;     // 0xb58200
    bool PlaceInRegion(SOCellPos& cell,SOCellPos source,std::uint8_t region) const; // 0xb582d0
    bool AdjustRegions(SOCellPos& a,SOCellPos& b) const;                       // 0xb58380
private:
    const PathGrid& mGrid;
    bool Valid() const { return mGrid.data && mGrid.width>=3 && mGrid.height>=3; }
    SOCellPos Local(SOCellPos) const;
    SOCellPos World(SOCellPos) const;
};
SOCellPos ClampToPathGrid(const PathGrid&,SOCellPos);                         // 0xb54a00
bool InPathInterior(const PathGrid&,SOCellPos);                               // 0xb54bd0
bool AdjustPathCell(const Sim&,EPathMoveType,SOCellPos&,std::uint8_t limit,unsigned span); // 0x83b2a0
bool AdjustPathPair(const Sim&,EPathMoveType,SOCellPos& from,SOCellPos& to,
                    unsigned span,std::uint8_t limit);                         // 0x83b330
bool AdjustUnitPath(const Sim&,const Unit&,SOCellPos& to,
                    unsigned span,std::uint8_t limit);                         // 0x83b3a0
} // namespace Moho
