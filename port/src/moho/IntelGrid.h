#pragma once
#include "STIMap.h"
#include "gpg/Geometry.h"
#include <cstdint>
#include <vector>

namespace Moho {

struct IntelCell { int x,z; };
IntelCell IntelCellAt(gpg::Vector3 position,int step);                          // 0x53afd0

struct SDelayedSubVizInfo {
    gpg::Vector3 position{};
    float radius=0;
    int ticks=0;

    SDelayedSubVizInfo()=default;
    SDelayedSubVizInfo(gpg::Vector3 p,float r,int t) : position(p),radius(r),ticks(t) {}
    SDelayedSubVizInfo(const SDelayedSubVizInfo&) noexcept;
    SDelayedSubVizInfo& operator=(const SDelayedSubVizInfo&) noexcept;
};
static_assert(sizeof(SDelayedSubVizInfo)==20);

class CIntelGrid {
public:
    // The simulation terrain outlives all grids referring to it.
    CIntelGrid(STIMap& map,int step);                                           // 0x53b890
    void Apply(gpg::Vector3 position,int cellRadius,bool add);                  // 0x53b6b0
    void Add(gpg::Vector3 position,unsigned radius);                            // 0x53b7d0
    void Remove(gpg::Vector3 position,unsigned radius);                         // 0x53b7f0
    void DelayRemoval(gpg::Vector3 position,unsigned radius,float seconds);     // 0x53b810
    void Advance(int ticks);                                                    // 0x53b920

    bool CoversCells(gpg::Rect2i cells) const;                                // 0x682840
    STIMap& Map() const { return *mMap; }
    int Step() const { return mStep; }
    int Width() const { return mWidth; }                                        // 0x53ba20
    int Height() const { return mHeight; }                                      // 0x53ba30
    std::int8_t& Cell(int x,int z) { return mCells[std::size_t(z)*mWidth+x]; }  // 0x53ba40
    std::int8_t Cell(int x,int z) const { return mCells[std::size_t(z)*mWidth+x]; }
    const auto& Cells() const { return mCells; }
    const auto& Delayed() const { return mDelayed; }

private:
    STIMap* mMap;
    int mWidth,mHeight;
    std::vector<std::int8_t> mCells;
    std::vector<SDelayedSubVizInfo> mDelayed;
    int mStep;
};

} // namespace Moho
