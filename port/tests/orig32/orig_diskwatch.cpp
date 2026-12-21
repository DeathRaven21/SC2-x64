#include "diskwatch_probe.h"
#include "../float_fixture.h"

namespace {
using namespace watch32;
static Listener listener;
static void Start() { Install(); }
static void Begin(const char* mask) {
    Call(0x47e2a0,{},{P(&listener),P(mask)});
    std::printf("b%d",Empty());
}
static bool Pending() {
    if (!listener.owner) return listener.events.first!=listener.events.last;
    return (Call(0x47e610,{0,0,0,0,P(&listener)})&255)!=0;
}
static void Send(const char* path,U action,uint64_t value) {
    SendEvent(&listener,path,action,value);
    std::printf("s%d",Pending());
}
static void Drain() {
    Events events{};
    Call(0x47e580,{0,0,0,0,0,P(&listener)},{P(&events)});
    std::printf("d%u",(P(events.last)-P(events.first))/U(sizeof(Event)));
    for (auto* e=events.first;e!=events.last;++e) {
        std::printf("[%s]",e->path.c_str());
        floats::Print(e->action);
        floats::Print(e->value);
    }
    Call(0x482300,{P(events.first),0,0,0,0,P(events.last)});
    std::free(events.first);
    std::printf("e%d",Pending());
}
static void End() {
    Call(0x47e3c0,{},{P(&listener)});
    if (!Empty()) std::abort();
}
#include "../diskwatch_script.inc"
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
