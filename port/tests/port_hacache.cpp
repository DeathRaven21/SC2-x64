#include "gpg/HaStar.h"
using Cache = gpg::HaStar::ClusterCache;
using Handle = gpg::HaStar::Cluster;
using Block = gpg::HaStar::OccupationData;
using Grid = gpg::HaStar::SubclusterData;
static int Owned(const Handle& h) { return !!h.Get()->cache + 2 * !!h.Get()->key; }
#include "hacache_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 50); }
