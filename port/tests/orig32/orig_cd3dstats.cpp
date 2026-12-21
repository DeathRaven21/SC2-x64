#include "engine_stats.h"
#include "../cd3dstats_fixture.h"

static auto* Lookup(const char* path, bool create) {
    return stats32::Lookup(stats32::Get(),path,create);
}
static U Increment(U op,int delta,bool unit) {
    static constexpr U fn[]{0x4321e0,0x432260,0x4322e0,0x432320};
    return op < 2 ? Call(fn[op],{},{U(delta),unit}) : Call(fn[op],{},{U(delta)});
}
static void Reset() { Call(0x431ec0); }
static void Finish() {}
#include "../cd3dstats_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 4096);
}
