#include "gpg/ClusterMap.h"
#include <cstdio>
#include <cstdlib>
using namespace gpg::HaStar;
using Rect = gpg::Rect2i;
static void ReadBlock(int, int, uint16_t*);
struct Source final : OccupationSource {
    void Read(int x, int y, OccupationData& out) override { ReadBlock(x, y, out.rows); }
};
static Source source;
struct Map : ClusterMap {
    Map(int w, int h, int levels, Rect padding) : ClusterMap(source, padding, w, h, ClusterCache{}, levels) {}
};
#include "hamap_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 600); }
