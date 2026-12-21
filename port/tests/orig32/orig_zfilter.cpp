#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Stream {
    void** vt;
    char *r0, *r1, *r2, *mWriteStart, *mWritePos, *mWriteEnd;
};
struct Sink : Stream {
    char buf[2050];
    bool fail;
    std::string committed;
    bool VirtWrite(const char* p, unsigned n);
    static bool __thiscall Write(Sink* s, const char* p, unsigned n) {
        return s->VirtWrite(p,n);
    }
    Sink(unsigned n, bool reject) : fail(reject) {
        static void* table[10] = {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,(void*)Write};
        vt = table;
        mWritePos = mWriteStart = buf;
        mWriteEnd = buf+n;
    }
};
struct Filter : Stream {
    uint32_t rest[16];
    char buf[1024];
    bool ended, closed;
    Filter(Sink& sink, unsigned mode) { Call(0xb83730,{P(&sink),0,0,0,P(this)},{mode}); }
    ~Filter() { Call(0xb837c0,{0,P(this)},{0}); }
    bool VirtWrite(const char* p, unsigned n) { return Call(0xb83850,{0,P(this)},{P(p),n}) & 255; }
    bool VirtFlush() { return Call(0xb838a0,{0,P(this)}) & 255; }
    bool Close(unsigned mode) { return Call(0xb838d0,{0,P(this)},{mode}) & 255; }
    void PutByte(unsigned c) { Call(0xb83460,{0,P(this)},{c}); }
    bool Ended() { return ended; }
    bool Closed() { return closed; }
};
static_assert(sizeof(Filter) == 0x460);
#include "../zfilter_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 400);
}
