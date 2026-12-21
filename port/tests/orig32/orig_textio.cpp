// orig32_textio.exe: runs tests/textio_script.inc against the ORIGINAL gpg text reader and writer.
// Streams are original MemBufferStream objects (constructors 0xb81f30 and 0xb82090). The C runtime's _vsnprintf
// (0xf21edc) is this process's, as in the gpgstr test.
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
struct OMemBuffer { uint32_t px, pn, begin, end; };
struct MStream { uint32_t vt, rs, rp, re, ws, wp, we; OMemBuffer out, in; };
struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct OReader { MStream* stream; uint8_t translate; };
struct OWriter { MStream* stream; int mode; uint8_t lastCR; };
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; return r; }
static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }
static MStream* g_s; static OReader g_r; static OWriter g_w;
static void DeleteStream() { Call(At<uint32_t>(g_s->vt)[0], R(0, P(g_s)), {0}); free(g_s); }

static void A_openReader(const std::string& input, bool translate) {
    OMemBuffer b{}; Call(0xb5aa70, R(0, static_cast<uint32_t>(input.size())), {P(&b)});
    memcpy(At<char>(b.begin), input.data(), input.size());
    g_s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb82090, R(P(g_s), P(&b)));
    Call(0x42fcf0, R(P(&b)));                                                 // this function's share of the buffer
    Call(0xb83290, R(P(&g_r), P(g_s)), {translate ? 1u : 0u});
}
static int A_readChar() { return static_cast<int>(Call(0xb832a0, R(0, 0, P(&g_r)))); }
static std::string A_readLine() {
    MsvcString m{}; Call(0xb83320, R(0, 0, P(&g_r)), {P(&m)});
    std::string s(m.res < 16 ? m.buf : m.ptr, m.size); Call(0x4034a0, R(0, P(&m))); return s;
}
static void A_closeReader() { DeleteStream(); }
static void A_openWriter(int mode, unsigned capacity) {
    g_s = static_cast<MStream*>(calloc(1, sizeof(MStream))); Call(0xb81f30, R(0, capacity), {P(g_s)});
    Call(0xb83490, R(P(&g_w), P(g_s))); g_w.mode = mode;
}
static void A_writeChar(char c) { Call(0xb83550, R(static_cast<uint8_t>(c), P(&g_w))); }
static void A_writeBuffer(const char* p, unsigned n) { Call(0xb83650, R(n, P(p)), {P(&g_w)}); }
static void A_writeString(const char* s) { MsvcString m{}; Call(0x4058a0, R(0, P(&m)), {P(s)}); Call(0xb83680, R(P(&m)), {P(&g_w)}); Call(0x4034a0, R(0, P(&m))); }
static void A_printf(int v, const char* s) { Call(0xb836c0, R(), {P(&g_w), P("%d:%s|"), static_cast<uint32_t>(v), P(s)}); }
static void A_newline() { Call(0xb834a0, R(0, 0, P(&g_w))); }
static std::string A_written() { return std::string(At<char>(g_s->ws), g_s->wp - g_s->ws); }
static void A_closeWriter() { DeleteStream(); }
#include "../textio_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
