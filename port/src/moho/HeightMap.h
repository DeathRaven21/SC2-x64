#pragma once
#include "DebugDraw.h"
#include "gpg/Rect.h"

namespace Moho {
class CBackgroundTaskControl;
namespace draw { struct Frustum; struct Ray; }

struct HeightRange {
    std::uint16_t low,high;
};

// A map with W x H cells has (W+1) x (H+1) samples. Level zero is
// computed directly from these samples. Levels 1..N have two grids.
class HeightMap {
public:
    struct Level {
        int width,height;
        std::vector<HeightRange> ranges;
        std::vector<std::uint16_t> errors;
    };
    HeightMap(int cellsX,int cellsZ);                                          // 0x49dfa0
    int Width() const { return width; }
    int Height() const { return height; }
    std::uint16_t* Data() { return samples.data(); }
    const std::uint16_t* Data() const { return samples.data(); }
    draw::HeightField View() const { return {Data(),width,height}; }
    int LevelCount() const { return int(levels.size()); }
    const Level& GetLevel(int lod) const { return levels.at(lod-1); }
    HeightRange Range(int x,int z,int lod=0) const;                            // 0x49db10
    gpg::AxisAlignedBox Bounds(int x,int z,int lod=0) const;                  // 0x49dd00
    void UpdateRanges(gpg::Rect2i cells);                                      // 0x49eab0
    void Fill(gpg::Rect2i samples,float value);                                // 0x49fc60
    void Copy(gpg::Rect2i samples,const std::uint16_t* source,int stride);     // 0x49fd40

    void UpdateErrors(gpg::Rect2i cells);                                      // 0x49e170
    void UpdateRowErrors(int x0,int z,int x1);                                // 0x49e1d0
    void UpdateErrors(CBackgroundTaskControl&,gpg::Rect2i cells);              // 0x49e200
    gpg::AxisAlignedBox VisibleBounds(const draw::Frustum&) const;              // 0x4a00b0
    bool Trace(const draw::Ray&,float& time) const;                            // 0x49ef50
    gpg::Vector3 Intersect(const draw::Ray&,draw::Point2* times=nullptr) const; // 0x49ee50

private:
    int width,height;
    std::vector<std::uint16_t> samples;
    std::vector<Level> levels;
    gpg::Rect2i ClipCells(gpg::Rect2i) const;
    std::uint16_t At(int x,int z) const;
    void ComputeErrors(CBackgroundTaskControl&,gpg::Rect2i);                   // 0x49e260
    void AddVisible(const draw::Frustum&,int x,int z,int lod,
                    std::uint32_t mask,gpg::AxisAlignedBox& bounds) const;      // 0x49fec0
    bool Clip(const draw::Ray&,float& first,float& last) const;                // 0x49f540
};
} // namespace Moho
