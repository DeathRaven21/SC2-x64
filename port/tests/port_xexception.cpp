// port64_xexception.exe: runs tests/xexception_script.inc against the 64-bit port of Moho::XException.
#include "../src/moho/XException.h"
#include <cstdlib>

typedef Moho::XException Obj;
static Obj* X_new1(const char* msg) { return new Moho::XException(msg); }
static Obj* X_new2(const char* msg, const uint32_t* frames32, int count) {
    void* frames[32];
    for (int i = 0; i < 32; i++) frames[i] = reinterpret_cast<void*>(static_cast<uintptr_t>(frames32[i]));
    return new Moho::XException(msg, frames, count);
}
static const char* X_what(Obj* x) { return x->what(); }
static int X_count(Obj* x) { return x->mCallstackCount; }
static uint32_t X_frame(Obj* x, int i) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(x->mCallstack[i])); }
static void X_delete(Obj* x) { delete x; }

#include "xexception_script.inc"

// The stand-ins take the place of the two platform functions that are not ported yet.
namespace Moho {
unsigned PLAT_GetCallStack(unsigned maxFrames, void** frames) { return FakeCapture(maxFrames, nullptr, frames); }
std::string PLAT_FormatCallstack(int count, void* const* frames) { return FakeFormat(count, nullptr, frames); }
}

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 3000); }
