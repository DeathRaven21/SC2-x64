#pragma once

namespace Moho {

int RoundToInt(float value);                              // 0x4107c0
int FloorToInt(float value);                              // 0x410660

// Signed grid traversal. Coordinates are reflected so each axis advances
// towards larger cell indices. The original obtains world-space cell
// coordinates by XORing the aligned index with its corresponding mask.
struct GridLine {
    float x0, y0, x1, y1;
    float dx, dy;
    int cellSize, cellX, cellY, maskX, maskY;

    // Cell sizes used by the engine are positive powers of two.
    GridLine(float fromX, float fromY, float toX, float toY, int size);  // 0x410430
    void SetCellSize(int size);                                         // 0x410510
};

// The floating-point sampler includes the initial point in remaining.
struct LineSamples {
    struct Point { int x, y; };
    float x, y, stepX, stepY;
    int remaining;

    LineSamples(float fromX, float fromY, float toX, float toY, float step); // 0x410680
    void Advance();                                                        // 0x410760
    Point RoundedPoint() const;                                            // 0x410780
};

} // namespace Moho
