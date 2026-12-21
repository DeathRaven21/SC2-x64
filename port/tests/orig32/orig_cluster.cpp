#include "cluster_fixture.h"
struct Rect { int x0, y0, x1, y1; };
static Rect Window(bool indices, unsigned level, unsigned x, unsigned y, unsigned w, unsigned h) {
    Rect r{};
    Call(indices ? 0xb707e0 : 0xb70770, {P(&r), level}, {x, y, w, h});
    return r;
}
static float Metric(float x, float y) { return Float(CallSSE(0xb70e80, {}, {Bits(x), Bits(y)})); }
static int Encode(uint16_t p, uint16_t q, float f) {
    int8_t code = -1;
    Call(0xb70f00, {P(&q), P(&p), 0, 0, P(&code)}, {Bits(f)});
    return code;
}
static unsigned Reduce(uint16_t* nodes, int8_t* edges, unsigned n) {
    const auto m = n * (n - 1) / 2;
    Vec<uint16_t> v{nodes, nodes+n, nodes+n, nodes};
    Vec<int8_t> e{edges, edges+m, edges+m, edges};
    Call(0xb70840, {}, {P(&v), P(&e)});
    n = v.end - v.start;
    if (unsigned(e.end - e.start) != n * (n - 1) / 2) abort();
    return n;
}
#include "../cluster_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
