// orig32_xexception.exe: runs tests/xexception_script.inc against the ORIGINAL Moho::XException code of the game exe.
// The two platform functions XException calls (stack capture 0x4ce8f0, stack formatter 0x4cedc0) need the running
// game; here they are redirected to the stand-ins of the script, which the port side uses as well.
#include "orig32.h"
#include <cstdlib>
#include <cstring>

struct Obj { unsigned char bytes[0x100]; };       // the 32-bit object is 0xc8 bytes
static Obj* X_new1(const char* msg) {
    Obj* x = static_cast<Obj*>(malloc(sizeof(Obj))); memset(x, 0xCD, sizeof(Obj));
    Call(0x405120, Regs{}, {P(x), P(msg)});                                    // stack = this, message
    return x;
}
static Obj* X_new2(const char* msg, const uint32_t* frames, int count) {
    Obj* x = static_cast<Obj*>(malloc(sizeof(Obj))); memset(x, 0xCD, sizeof(Obj));
    Regs r{}; r.esi = P(x); Call(0x405270, r, {P(msg), P(frames), static_cast<uint32_t>(count)});   // esi = this
    return x;
}
static const char* X_what(Obj* x) { Regs r{}; r.ecx = P(x); return reinterpret_cast<const char*>(static_cast<uintptr_t>(Call(0x405350, r))); }
static int X_count(Obj* x) { int n; memcpy(&n, x->bytes + 0xa8, 4); return n; }
static uint32_t X_frame(Obj* x, int i) { uint32_t a; memcpy(&a, x->bytes + 0x28 + 4 * i, 4); return a; }
static void X_delete(Obj* x) { Regs r{}; r.esi = P(x); Call(0x405210, r); free(x); }              // destructor: esi = this

#include "../xexception_script.inc"

// std::string as the exe's compiler lays it out: the result type of the formatter
struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
static unsigned __cdecl StubCapture(unsigned maxFrames, uint32_t* out) { return FakeCapture(maxFrames, out, nullptr); }
static MsvcString* __cdecl StubFormat(MsvcString* out, int count, const uint32_t* frames) {
    std::string s = FakeFormat(count, frames, nullptr);
    out->proxy = 0;
    out->size = static_cast<uint32_t>(s.size());
    if (s.size() < 16) { memcpy(out->buf, s.c_str(), s.size() + 1); out->res = 15; }
    else { out->ptr = static_cast<char*>(malloc(s.size() + 1)); memcpy(out->ptr, s.c_str(), s.size() + 1); out->res = static_cast<uint32_t>(s.size()); }
    return out;
}

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0x4ce8f0, reinterpret_cast<void*>(StubCapture));
    HookJump(0x4cedc0, reinterpret_cast<void*>(StubFormat));
    return RunScript(argc > 1 ? atoi(argv[1]) : 3000);
}
