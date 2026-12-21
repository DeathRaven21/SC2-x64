#include "gpg/HaStar.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static void Check(const uint16_t* rows) {
    gpg::HaStar::OccupationData block;
    memcpy(block.rows, rows, sizeof block.rows);
    gpg::fastvector_n<uint16_t,16> nodes;
    gpg::fastvector_n<int8_t,120> edges;
    block.Entrances(nodes);
    block.Costs(nodes, edges);
    for (auto p : nodes) printf("%04x", p);
    putchar('/');
    for (auto e : edges) printf("%02x", uint8_t(e));
    putchar('/');
    auto cluster = block.Build();
    unsigned n = cluster.Size();
    for (unsigned j = 0; j < 1 + n * 2 + gpg::HaStar::EdgeCount(n); ++j)
        printf("%02x", cluster.Get()->Payload()[j]);
}
#include "occupation_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 10000); }
