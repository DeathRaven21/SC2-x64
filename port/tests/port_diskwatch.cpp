#include "../src/moho/DiskWatchListener.h"
#include "float_fixture.h"
#include <memory>

namespace {
using namespace Moho;
static CDiskWatchHost host;
static std::unique_ptr<CDiskWatchListener> listener;
static void Start() {}
static void Begin(const char* mask) {
    listener=std::make_unique<CDiskWatchListener>(&host,mask);
    std::printf("b%d",host.Empty());
}
static void Send(const char* path,unsigned action,uint64_t value) {
    SDiskWatchEvent e{path,action,value};
    if (!host.Empty()) host.Notify(e);
    else listener->Notify(e);
    std::printf("s%d",listener->HasEvents());
}
static void Drain() {
    auto events=listener->TakeEvents();
    std::printf("d%u",unsigned(events.size()));
    for (auto& e:events) {
        std::printf("[%s]",e.path.c_str());
        floats::Print(e.action);
        floats::Print(e.value);
    }
    std::printf("e%d",listener->HasEvents());
}
static void End() {
    listener.reset();
    if (!host.Empty()) std::abort();
}
#include "diskwatch_script.inc"
}
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 4096); }
