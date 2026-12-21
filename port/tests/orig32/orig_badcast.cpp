// orig32_badcast.exe: runs tests/badcast_script.inc against the ORIGINAL gpg::BadRefCast constructors.
// The object is built in place (0x28 bytes: vtable, exception fields, std::string at +0xc), its message is read
// from the string, and the original destructor (0xb5c0f0, esi = this) frees it.
#include "orig32.h"
#include <cstdlib>
#include <cstring>
#include <string>
struct OCast { uint32_t vt, what, doFree; uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
static std::string Text(OCast& e) {
    std::string s(e.res < 16 ? e.buf : e.ptr, e.size);
    Regs r{}; r.esi = P(&e); Call(0xb5c0f0, r);
    return s;
}
static std::string A_cast1(const char* prefix, const char* text) {
    OCast e{}; Regs r{}; r.ecx = prefix ? P(prefix) : 0; Call(0xb5c230, r, {P(&e), P(text)}); return Text(e);
}
static std::string A_cast2(const char* prefix, const char* from, const char* to) {
    OCast e{}; Regs r{}; r.ecx = prefix ? P(prefix) : 0; Call(0xb5c310, r, {P(&e), P(from), P(to)}); return Text(e);
}
#include "../badcast_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 3000);
}
