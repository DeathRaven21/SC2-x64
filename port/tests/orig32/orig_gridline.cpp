#include "orig32.h"
#include "../float_fixture.h"
using floats::Bits;
using floats::FromBits;
struct Grid {
    float x0, y0, x1, y1, dx, dy;
    int cellSize, cellX, cellY, maskX, maskY;
};
struct Samples { float x, y, stepX, stepY; int remaining; };
struct Point { int x, y; };

static int Floor(float x) { return int(Call(0x410660, {}, {Bits(x)})); }
static int Round(float x) { return int(Call(0x4107c0, {}, {Bits(x)})); }
static Point Pair(int x, int y) {
    Point p{};
    Call(0x4107e0, {P(&p), P(&x)}, {P(&y)});
    return p;
}
static float Absolute(float x) { return float(CallF(0x4107f0, {}, {Bits(x)})); }
static float Maximum(float x, float y) { return FromBits(CallSSE(0x410800, {0,0,0,0,0,0,Bits(x),Bits(y)})); }
static Grid StartGrid(float x0, float y0, float x1, float y1, int size) {
    Grid grid{};
    Call(0x410430, {unsigned(size), P(&grid), 0,0,0,0, Bits(x1), Bits(x0)}, {Bits(y0), Bits(y1)});
    return grid;
}
static void SetSize(Grid& g, int size) { Call(0x410510, {unsigned(size), P(&g)}); }
static Samples StartSamples(float x0, float y0, float x1, float y1, float step) {
    Samples s{};
    Call(0x410680, {0,P(&s),0,0,0,0,0,0,Bits(step)}, {Bits(x0),Bits(y0),Bits(x1),Bits(y1)});
    return s;
}
static Point Rounded(const Samples& s) {
    Point p{};
    Call(0x410780, {P(&p), P(&s)});
    return p;
}
static void Advance(Samples& s) { Call(0x410760, {P(&s)}); }

#include "../gridline_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 5000);
}
