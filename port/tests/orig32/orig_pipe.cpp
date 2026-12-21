#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Pipe {
    void* vt;
    char *mReadStart, *mReadPos, *mReadEnd, *mWriteStart, *mWritePos, *mWriteEnd;
    uint32_t extra[14]{};
    Pipe() { Call(0xb825c0, {}, {P(this)}); }
    ~Pipe() { Call(0xb826a0, {0,P(this)}, {0}); }
    unsigned Buffered() { return Call(0xb827a0, {0,P(this)}); }
    unsigned VirtRead(char* p, unsigned n) { return Call(0xb82860,{0,P(this)},{P(p),n}); }
    unsigned VirtReadNonBlocking(char* p, unsigned n) { return Call(0xb82880,{0,P(this)},{P(p),n}); }
    bool VirtAtEnd() { return (Call(0xb82ab0,{0,P(this)}) & 255) != 0; }
    bool VirtWrite(const char* p, unsigned n) { return (Call(0xb82b30,{0,P(this)},{P(p),n}) & 255) != 0; }
    bool VirtFlush() { return (Call(0xb82d50,{0,P(this)}) & 255) != 0; }
    bool Close(unsigned flags) { return (Call(0xb82e50,{0,P(this)},{flags}) & 255) != 0; }
    void PutByte(unsigned value) { Call(0xb83460,{0,P(this)},{value}); }
    int GetByte() { return Call(0x46fcb0,{0,P(this)}); }
};
static_assert(sizeof(Pipe) == 0x54);
#include "../pipe_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 300);
}
