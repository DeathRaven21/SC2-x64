#include "cluster_fixture.h"
#include <cstdio>
static void Check(const uint16_t* rows) {
    uint16_t p[16];
    int8_t e[120];
    Vec<uint16_t> nodes{p,p,p+16,p};
    Vec<int8_t> edges{e,e,e+120,e};
    Call(0xb75ff0, {}, {P(rows), P(&nodes)});
    Call(0xb761e0, {}, {P(rows), P(&nodes), P(&edges)});
    for (auto i = nodes.start; i != nodes.end; ++i) printf("%04x", *i);
    putchar('/');
    for (auto i = edges.start; i != edges.end; ++i) printf("%02x", uint8_t(*i));
    putchar('/');
    if (nodes.start != p) free(nodes.start);
    if (edges.start != e) free(edges.start);
    Handle cluster;
    Call(0xb768b0, {0,0,0,0,0,P(rows)}, {P(&cluster)});
    unsigned n = cluster.Size();
    for (unsigned j = 0; j < 1 + n * 2 + n * (n - 1) / 2; ++j)
        printf("%02x", cluster.Get()[12+j]);
}
#include "../occupation_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 10000);
}
