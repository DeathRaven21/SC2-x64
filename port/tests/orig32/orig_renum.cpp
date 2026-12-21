// orig32_renum.exe: runs tests/renum_script.inc against the ORIGINAL gpg::REnumType functions.
// The object is 0x78 zeroed bytes with the RType part built by the original constructor; the functions under test
// are called directly (they do not go through the object's virtual table).
#include "orig32.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct OEnum { uint8_t rtype[0x64]; const char* prefix; uint32_t proxy, first, last, end; };
struct ORef { uint32_t obj, type; };
static OEnum* g_enum;
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.edi = edi; return r; }

static int __cdecl IgnoreExit(void*) { return 0; }
static const char* E_token() {
    HookJump(0xefdfec, (void*)IgnoreExit);
    HookJump(0xefecbe, (void*)sprintf);
    Call(0xb5d550); // int type for unnamed values
    const auto t = Call(0xb65e60);
    if (Call(0xb5c4a0, {}, {0x1574724}) != t) abort();
    g_enum = reinterpret_cast<OEnum*>(t);
    if (*reinterpret_cast<int*>(t + 8) != 4 || g_enum->last - g_enum->first != 40) abort();
    return reinterpret_cast<const char*>(Call(0xb65ee0, R(0, t)));
}
static void E_new(const char* prefix) { g_enum = static_cast<OEnum*>(calloc(1, sizeof(OEnum))); Call(0xb5cb00, R(0, P(g_enum))); g_enum->prefix = prefix; }
static void E_add(const char* name, int value) { Call(0xb5cd90, R(P(name), static_cast<uint32_t>(value)), {P(g_enum)}); }
static int E_set(const char* text, int* out) { ORef r{P(out), P(g_enum)}; return Call(0xb5ceb0, R(0, P(g_enum)), {P(&r), P(text)}) & 0xff; }
static const char* E_strip(const char* text) { return reinterpret_cast<const char*>(static_cast<uintptr_t>(Call(0xb5cd40, R(P(text)), {P(g_enum)}))); }
static int E_value(const char* name, int* out) { return Call(0xb5cdc0, R(0, 0, P(g_enum)), {P(name), P(out)}) & 0xff; }
static std::string E_lexical(int value) {
    ORef r{P(&value), P(g_enum)}; MsvcString s{}; s.res = 15;
    Call(0xb5ce00, R(0, P(g_enum)), {P(&s), P(&r)});
    std::string out(s.res < 16 ? s.buf : s.ptr, s.size);
    Call(0x4034a0, R(0, P(&s)));
    return out;
}
static int E_parse(const char* text, unsigned cut, int* out) { return Call(0xb632e0, R(0, P(text)), {P(text + cut), P(out)}) & 0xff; }

#include "../renum_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
