#pragma once
#include "float_fixture.h"

namespace device_test {
using U = std::uint32_t;
static void Require(bool ok, int line) {
    if (!ok) {
        std::fprintf(stderr, "cd3d failure at line %d\n", line);
        std::abort();
    }
}
#define Check(test) Require((test),__LINE__)

template<class... Values> static void Trace(char code, Values... values) {
    std::putchar(code);
    (floats::Print(U(values)), ...);
}
struct Pair { U x, y; };
struct View { U x, y, w, h; float lo, hi; };
struct Batch {
    U first, last, base, index, indices, vertices, topology;
    U a, b, c;
};
static bool ownThread;
static bool fillView;
static View viewport;
static void ReadView(View& v) {
    Trace('g',v.x,v.y,v.w,v.h,floats::Bits(v.lo),floats::Bits(v.hi));
    if (fillView) v = viewport;
}
static void WriteView(const View& v) {
    Trace('s',v.x,v.y,v.w,v.h,floats::Bits(v.lo),floats::Bits(v.hi));
    viewport = v;
}
static void Area(const RECT* r) {
    if (r) floats::Print(*r);
    else std::putchar('-');
}
static void Copy(char op, U a, U b, const RECT* from, const RECT* to, bool linear) {
    Trace(op,a,b,U(linear));
    Area(from);
    Area(to);
}
static void Draw(char kind, U topology, U min, U vertices, U indices, U start, U base) {
    Trace(kind,topology,min,vertices,indices,start,base);
}
static void Clear(bool color, bool depth, bool stencil, U argb, float z, U mask) {
    Trace('C',color,depth,stencil,argb,floats::Bits(z),mask);
}
} // namespace device_test
