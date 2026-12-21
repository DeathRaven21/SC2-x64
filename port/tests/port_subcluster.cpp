#include "gpg/HaStar.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using Grid = gpg::HaStar::SubclusterData;
static uint32_t Bits(float f) { uint32_t bits; memcpy(&bits, &f, 4); return bits; }
static std::vector<uint16_t> Border(const Grid& grid) {
    gpg::fastvector_n<uint16_t,64> v;
    grid.Border(v);
    return {v.begin(), v.end()};
}
static void Neighbors(const Grid& grid, uint16_t p, float spent) {
    std::vector<gpg::HaStar::Successor> v;
    grid.Expand(p, spent, v);
    for (const auto& s : v) printf(" %04x:%08x:%08x", s.point, Bits(s.step), Bits(s.total));
}
static void DumpResult(const Grid& grid) {
    auto c = grid.Build();
    unsigned len = 1 + 2 * c.Size() + gpg::HaStar::EdgeCount(c.Size());
    for (unsigned j = 0; j < len; ++j) printf("%02x", c.Get()->Payload()[j]);
}
#include "subcluster_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 1000); }
