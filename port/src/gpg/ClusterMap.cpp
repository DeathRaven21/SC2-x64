#include "gpg/ClusterMap.h"
#include <algorithm>
#include <climits>
#include <stdexcept>

namespace gpg::HaStar {

// One shared zero-node block (0x152050c), also used by 0xb7a770.
static const Cluster& EmptyCluster() {
    static const Cluster empty = [] {
        Cluster c;
        c.Assign(nullptr, nullptr, 0);
        return c;
    }();
    return empty;
}

ClusterMap::ClusterMap(OccupationSource& source, Rect2i padding, int width, int height,
                       const ClusterCache& cache, int levels)
    : mLevels(levels), mSource(source), mCache(cache), mPadding(padding) {
    if (levels < 0 || levels > 3 || width < 0 || height < 0 || width > INT_MAX-127 || height > INT_MAX-127)
        throw std::invalid_argument("invalid cluster map dimensions");
    const int n = CellSize[levels];
    mWidth = (width + n - 1) & -n;
    mHeight = (height + n - 1) & -n;
    for (int l = 1; l <= levels; ++l) {
        const int w = mWidth >> Shift[l], h = mHeight >> Shift[l];
        const size_t count = size_t(w) * h;
        if (count > INT_MAX) throw std::length_error("too many clusters");
        mTiles[l].assign(count, EmptyCluster()); // 0xb7b190
        mDirty[l].Resize(w, h);
        mDirty[l].FillRect(0, 0, w, h, true);
    }
}

// 0xb7a9d0. A clean tile is free, even if the budget is exhausted. A parent
// that has finished its last child is charged too, without another budget test.
bool ClusterMap::Ensure(int x, int y, int level, int& budget) {
    if (level < 1 || level > mLevels) throw std::out_of_range("invalid cluster level");
    auto& dirty = mDirty[level];
    if (x < 0 || x >= dirty.mWidth || y < 0 || y >= dirty.mHeight)
        throw std::out_of_range("invalid cluster position");
    if (!(dirty.mBits[y * dirty.mStride + (x >> 5)] & (1u << (x & 31)))) return true;
    if (budget <= 0) return false;
    auto& tile = mTiles[level][y * dirty.mWidth + x];
    if (level == 1) {
        OccupationData data;
        mSource.Read(x * 8, y * 8, data);
        tile = mCache.Get(data);
    } else {
        SubclusterData grid;
        grid.level = level - 1;
        for (int i = 0; i < 16; ++i) {
            int cx = x * 4 + (i % 4), cy = y * 4 + (i / 4);
            if (!Ensure(cx, cy, level - 1, budget)) return false;
            grid.children[i] = At(level - 1, cx, cy);
        }
        tile = mCache.Get(grid);
    }
    budget -= 10;
    dirty.Clear(x, y);
    return true;
}

Rect2i ClusterMap::Cells(int level, int x, int y) const { // 0xb7ade0
    return CellWindow(level, x, y, mWidth, mHeight);
}
Rect2i ClusterMap::Cells(int level, Rect2i r) const { // 0xb7ae10
    const int n = CellSize[level];
    return {std::max((r.x0 - 1) & -n, 0), std::max((r.y0 - 1) & -n, 0),
            std::min(((r.x1 + n - 1) & -n) + 1, mWidth),
            std::min(((r.y1 + n - 1) & -n) + 1, mHeight)};
}
Rect2i ClusterMap::Indices(int level, int x, int y) const { // 0xb7ae80
    return IndexWindow(level, x, y, mWidth >> Shift[level], mHeight >> Shift[level]);
}
Rect2i ClusterMap::Indices(int level, Rect2i r) const { // 0xb7aec0
    const int s = Shift[level];
    return {std::max((r.x0 - 1) >> s, 0), std::max((r.y0 - 1) >> s, 0),
            std::min(((r.x1 - 1) >> s) + 1, mWidth >> s),
            std::min(((r.y1 - 1) >> s) + 1, mHeight >> s)};
}

void ClusterMap::Force(int x, int y, int level) { // 0xb7af30
    int budget;
    do { budget = INT_MAX; } while (!Ensure(x, y, level, budget));
}

void ClusterMap::Invalidate(Rect2i r) { // 0xb7af60
    r.x0 += mPadding.x0; r.y0 += mPadding.y0;
    r.x1 += mPadding.x1; r.y1 += mPadding.y1;
    mDone = false;
    for (int level = 1; level <= mLevels; ++level) {
        auto b = Indices(level, r);
        mDirty[level].FillRect(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, true);
    }
}

void ClusterMap::Update(int& budget) { // 0xb7b030
    const bool unlimited = budget == INT_MAX;
    while (!mDone && budget > 0) {
        int x, y;
        if (!mDirty[mLevels].FindSetBit(&x, &y, &mCursor)) {
            mDone = true;
            break;
        }
        if (unlimited) budget = INT_MAX;
        Ensure(x, y, mLevels, budget);
    }
}

} // namespace gpg::HaStar
