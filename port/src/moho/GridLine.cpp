#include "GridLine.h"
#include <cmath>
#include <climits>

namespace Moho {

namespace {
// x87 FISTP returns the integer indefinite on overflow or an unordered
// operand with floating-point exceptions masked.
int ToInt(float integral) {
    if (!(integral >= -2147483648.f && integral < 2147483648.f)) return INT_MIN;
    return static_cast<int>(integral);
}
int Sum(int a, int b) { return int(unsigned(a) + unsigned(b)); }
}

int RoundToInt(float value) { return ToInt(std::nearbyint(value)); }

int FloorToInt(float value) {
    const float rounded = std::nearbyint(value);
    // FCOMI also sets carry for unordered operands.
    return Sum(ToInt(rounded), value >= rounded ? 0 : -1);
}

GridLine::GridLine(float fromX, float fromY, float toX, float toY, int size)
    : x0(fromX), y0(fromY), x1(toX), y1(toY), cellSize(size), maskX(0), maskY(0) {
    if (!(x1 >= x0)) {
        x0 = -x0;
        x1 = -x1;
        maskX = -size;
    }
    if (!(y1 >= y0)) {
        y0 = -y0;
        y1 = -y1;
        maskY = -size;
    }
    dx = x1 - x0;
    dy = y1 - y0;
    cellX = FloorToInt(x0) & -size;
    cellY = FloorToInt(y0) & -size;
}

void GridLine::SetCellSize(int size) {
    if (size >= cellSize) {
        maskX &= -size;
        maskY &= -size;
        cellX &= -size;
        cellY &= -size;
        cellSize = size;
        return;
    }
    if (float(cellX) <= x0 && float(cellY) <= y0) {
        // Still at the origin. Realign both axes directly.
        cellSize = size;
        if (maskX) maskX = -size;
        if (maskY) maskY = -size;
        cellX = FloorToInt(x0) & -size;
        cellY = FloorToInt(y0) & -size;
        return;
    }
    // Away from the origin, refine one level at a time. The order of the
    // two cross-product comparisons determines the result at a corner.
    do {
        cellSize >>= 1;
        maskX >>= 1;
        maskY >>= 1;
        const int midY = Sum(cellY, cellSize);
        if ((float(cellX) - x1) * dy >= (float(midY) - y1) * dx) {
            cellY = midY;
        } else {
            const int midX = Sum(cellX, cellSize);
            if ((float(cellY) - y1) * dx >= (float(midX) - x1) * dy)
                cellX = midX;
        }
    } while (size < cellSize);
}

LineSamples::LineSamples(float fromX, float fromY, float toX, float toY, float step)
    : x(fromX), y(fromY) {
    // Both differences are compared on the x87 stack and stored as two
    // separate floats before the scalar SSE division and multiplication.
    const double dx = double(toX) - fromX;
    const double dy = double(toY) - fromY;
    const float extent = float(std::fabs(dy) > std::fabs(dx) ? std::fabs(dy) : std::fabs(dx));
    if (extent == 0) {
        stepX = stepY = 0.f;
        remaining = 1;
        return;
    }
    const float scale = 1.f / extent;
    stepX = (scale * float(dx)) * step;
    stepY = (scale * float(dy)) * step;
    remaining = Sum(FloorToInt(extent / step), 1);
}

void LineSamples::Advance() {
    x += stepX;
    y += stepY;
    remaining = Sum(remaining, -1);
}

LineSamples::Point LineSamples::RoundedPoint() const {
    return {RoundToInt(x), RoundToInt(y)};
}

} // namespace Moho
