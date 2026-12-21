#pragma once
#include "gpg/BitArray2D.h"
#include "gpg/HaStar.h"

namespace gpg::HaStar {

class OccupationSource {
public:
    virtual void Read(int x, int y, OccupationData& out) = 0;
protected:
    ~OccupationSource() = default;
};

// Original 0xb7a780..0xb7b230. Level 1 consists of 8x8 tiles. Each successive
// tile covers 4x4 tiles from the previous level. Rectangles have exclusive upper bounds.
class ClusterMap {
public:
    ClusterMap(OccupationSource& source, Rect2i padding, int width, int height,
               const ClusterCache& cache, int levels);
    bool Ensure(int x, int y, int level, int& budget);
    void Force(int x, int y, int level);
    void Invalidate(Rect2i changed);
    void Update(int& budget);
    Rect2i Cells(int level, int x, int y) const;
    Rect2i Cells(int level, Rect2i rect) const;
    Rect2i Indices(int level, int x, int y) const;
    Rect2i Indices(int level, Rect2i rect) const;

    int Width() const { return mWidth; }
    int Height() const { return mHeight; }
    bool Done() const { return mDone; }
    unsigned Cursor() const { return mCursor; }
    const BitArray2D& Dirty(int level) const { return mDirty[level]; }
    const Cluster& At(int level, int x, int y) const { return mTiles[level][y * mDirty[level].mWidth + x]; }
private:
    int mLevels, mWidth, mHeight;
    OccupationSource& mSource;
    ClusterCache mCache;
    std::vector<Cluster> mTiles[4];
    BitArray2D mDirty[4];
    bool mDone = false;
    unsigned mCursor = 0;
    Rect2i mPadding;
};
} // namespace gpg::HaStar
