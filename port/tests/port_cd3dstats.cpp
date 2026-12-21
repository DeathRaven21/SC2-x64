#include "../src/moho/D3DDevice.h"
#include "../src/moho/EngineStats.h"
#include "cd3dstats_fixture.h"
#include <thread>

static Moho::CD3DDevice device;
static auto* Lookup(const char* path, bool create) {
    return Moho::EngineStats::Get().GetItem(path,create);
}
static U Increment(U op,int delta,bool unit) {
    switch (op) {
    case 0: return U(device.AddPrimitives(delta,unit));
    case 1: return U(device.AddVertices(delta,unit));
    case 2: return U(device.AddQuadBatches(delta));
    default: return U(device.AddTextBatches(delta));
    }
}
static void Reset() { device.ResetCounters(); }
static void Finish() {
    auto& tree = Moho::EngineStats::Get();
    tree.Remove("Render");
    if (Lookup(paths[2],false)) std::abort();
    auto update = [] {
        for (unsigned i = 0; i < 1000; ++i) device.AddVertices(1,i % 2 == 0);
    };
    std::thread a(update), b(update);
    for (unsigned i = 0; i < 200; ++i) tree.Remove("Render");
    a.join();
    b.join();
    Reset();
    std::thread c(update), d(update);
    c.join();
    d.join();
    if (Lookup(paths[2],false)->mValue != 2000 || Lookup(paths[5],false)->mValue != 1000)
        std::abort();
}
#include "cd3dstats_script.inc"
int main(int argc,char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 4096); }
