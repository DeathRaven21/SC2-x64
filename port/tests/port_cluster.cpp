#include "gpg/HaStar.h"
#include <cstring>
#include <cstdlib>
using Handle = gpg::HaStar::Cluster;
using namespace gpg::HaStar;
static uint32_t Bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static auto Window(bool indices, int level, int x, int y, int w, int h) {
    return (indices ? IndexWindow : CellWindow)(level, x, y, w, h);
}
static float Metric(float x, float y) { return Octile(x, y); }
static int Encode(uint16_t p, uint16_t q, float f) { return EncodeCost(p, q, f); }
static unsigned Reduce(uint16_t* nodes, int8_t* edges, unsigned n) {
    gpg::fastvector_n<uint16_t,64> v;
    gpg::fastvector_n<int8_t,200> e;
    v.InsertRange(v.end(), nodes, nodes + n);
    e.InsertRange(e.end(), edges, edges + EdgeCount(n));
    Compact(v, e);
    memcpy(nodes, v.begin(), v.size() * sizeof(*nodes));
    memcpy(edges, e.begin(), e.size());
    if (e.size() != EdgeCount(v.size())) std::abort();
    return static_cast<unsigned>(v.size());
}
#include "cluster_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
