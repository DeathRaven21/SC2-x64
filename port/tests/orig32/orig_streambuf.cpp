#include "orig32.h"
#include <cstdio>
#include <cstdlib>

// Supply the old standard library base without constructing a 2008 locale.
// The original base's own initializer sets up the pointer aliases.
static void __stdcall Init(void* p) { Call(0x4a2f70, {P(p)}); }
static void __thiscall Destroy(void*) {}
static void Capture(const char*);
static void __stdcall DebugOut(const char* s) { Capture(s); }
struct Base {
    uint32_t words[15]{};
    int Visible() { return words[10]; }
    int Left() { return words[11]; }
};

struct Debug : Base {
    char storage[260];
    Debug() { Call(0xb7b230, {0,0,0,0,P(this)}); }
    ~Debug() { Call(0xb7b260, {0,P(this)}, {0}); }
    int Put(int c) {
        if (!Left()) return Overflow(c);
        *reinterpret_cast<char*>(words[7]++) = char(c);
        --words[11];
        return c;
    }
    int Overflow(unsigned c) { return Call(0xb7b2e0, {0,P(this)}, {c}); }
    int Flush() { return Call(0xb7b330, {0,P(this)}); }
};
struct Pipe : Base {
    uint32_t body[6]{};
    Pipe() { Call(0xb7b3b0, {}, {P(this)}); }
    ~Pipe() { Call(0xb7b480, {0,P(this)}, {0}); }
    int Overflow(unsigned c) { return Call(0xb7b5a0, {0,P(this)}, {c}); }
    int Flush() { return Call(0xb7bb30, {0,P(this)}); }
    int Write(const char* p, unsigned n) { return Call(0xb7b680, {0,P(this)}, {P(p),n}); }
    int Read(char* p, unsigned n) { return Call(0xb7b9a0, {0,P(this)}, {P(p),n}); }
    int Peek() { return Call(0xb7b840, {0,P(this)}); }
    int Ready() { return Call(0xb7b7a0, {0,P(this)}); }
};
static_assert(sizeof(Pipe) == 0x54);
#include "../streambuf_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0x4a2fd0, (void*)Init);
    HookJump(0xefa331, (void*)Destroy);
    SetImport(0x10c536c, (void*)DebugOut);
    return Run(argc > 1 ? atoi(argv[1]) : 5000);
}
