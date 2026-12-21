// orig32_gpgstr.exe: runs tests/gpgstr_script.inc against the ORIGINAL gpg string helpers (exe 0xb80240 .. 0xb81020).
// Redirected: the allocator (by the loader) and the C runtime's _vsnprintf at 0xf21edc, which goes to this process's
// C runtime (the original one needs start-up state the harness does not create; the port uses the toolchain's too).
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };            // the exe's std::string
struct MsvcWString { uint32_t proxy; union { uint16_t buf[8]; uint16_t* ptr; }; uint32_t size, res; };     // and std::wstring
static std::string Take(MsvcString& s) {
    std::string r(s.res < 16 ? s.buf : s.ptr, s.size);
    if (s.res >= 16) free(s.ptr);
    return r;
}
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t edx = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.edx = edx; r.esi = esi; r.edi = edi; return r; }

static unsigned S_decode(const char* s, unsigned* used) { uint32_t c = 0; uint32_t e = Call(0xb80240, R(P(s)), {P(&c)}); *used = e - P(s); return c & 0xffff; }
static int S_encode(unsigned short c, int lim, char* buf) { return static_cast<int>(Call(0xb802d0, R(0, c, lim ? P(buf + lim) : 0), {P(buf)}) - P(buf)); }
static int S_len(const char* s) { return static_cast<int>(Call(0xb80390, R(0, P(s)))); }
static std::vector<unsigned short> S_u2w(const char* s) {
    MsvcWString w; memset(&w, 0, sizeof w);
    Call(0xb80460, Regs{}, {P(&w), P(s)});
    const uint16_t* p = w.res < 8 ? w.buf : w.ptr;
    std::vector<unsigned short> r(p, p + w.size);
    if (w.res >= 8) free(w.ptr);
    return r;
}
static std::string S_w2u(const unsigned short* w) { MsvcString s; memset(&s, 0, sizeof s); Call(0xb803c0, R(0, P(w)), {P(&s)}); return Take(s); }
static std::string S_sub(const char* t, int start, int count) { MsvcString s; memset(&s, 0, sizeof s); Call(0xb80570, R(0, static_cast<uint32_t>(count), 0, 0, P(&s)), {P(t), static_cast<uint32_t>(start)}); return Take(s); }
static int S_off(const char* s, int n) { return static_cast<int>(Call(0xb80600, Regs{}, {P(s), static_cast<uint32_t>(n)})); }
static std::string Str2(uint32_t fn, const char* t) { MsvcString s; memset(&s, 0, sizeof s); Call(fn, Regs{}, {P(&s), P(t)}); return Take(s); }
static std::string S_trim(const char* s) { return Str2(0xb80960, s); }
static std::string S_upper(const char* s) { return Str2(0xb80b00, s); }
static std::string S_lower(const char* s) { return Str2(0xb80bd0, s); }
static std::string S_chop(const char* t, char c) { MsvcString s; memset(&s, 0, sizeof s); Call(0xb81020, R(0, 0, 0, P(&s)), {P(t), static_cast<uint32_t>(static_cast<unsigned char>(c))}); return Take(s); }
static int S_xtoi(const char* s) { return static_cast<int>(Call(0xb80a60, Regs{}, {P(s)})); }
static int S_atoi(const char* s) { return static_cast<int>(Call(0xb80ac0, Regs{}, {P(s)})); }
static int S_ends(const char* t, const char* s) { return Call(0xb80ca0, Regs{}, {P(t), P(s)}) & 0xff; }
static int S_endsi(const char* t, const char* s) { return Call(0xb80d50, Regs{}, {P(t), P(s)}) & 0xff; }
static int S_ident(const char* s) { return Call(0xb80de0, Regs{}, {P(s)}) & 0xff; }
static int S_wild(const char* t, const char* p) { return static_cast<int>(Call(0xb80eb0, Regs{}, {P(t), P(p)})); }
static std::string S_printf(const char* f, int v, const char* t, bool stringOnly) {
    MsvcString s; memset(&s, 0, sizeof s);
    if (stringOnly) Call(0xb80640, R(0, 0, 0, P(&s)), {P(f), P(t)});
    else Call(0xb80640, R(0, 0, 0, P(&s)), {P(f), static_cast<uint32_t>(v), P(t), 'q'});
    return Take(s);
}

struct MsvcVector { uint32_t proxy; MsvcString* first; MsvcString* last; MsvcString* end; };               // std::vector<std::string>
static void Make(MsvcString* s, const char* text) { memset(s, 0, sizeof *s); Call(0x4058a0, R(0, P(s)), {P(text)}); }   // std::string(const char*): ecx = this
static std::vector<std::string> S_tokens(const char* t, const char* d) {
    MsvcVector v; memset(&v, 0, sizeof v);
    Call(0xb808c0, R(0, 0, 0, P(d), P(&v)), {P(t)});
    std::vector<std::string> r;
    for (MsvcString* s = v.first; s != v.last; s++) r.push_back(Take(*s));
    free(v.first);
    return r;
}
static std::string S_token1(const char* t, const char* d, int* ok, int* at) {
    MsvcString tok; Make(&tok, "zz"); const char* cur = t;
    *ok = Call(0xb807b0, Regs{}, {P(&cur), P(d), P(&tok)}) & 0xff; *at = cur ? static_cast<int>(cur - t) : -1;
    return Take(tok);
}
static std::string S_replace(const char* t, const char* f, const char* r, int* n) { MsvcString s; Make(&s, t); *n = static_cast<int>(Call(0xb80f90, R(P(&s)), {P(f), P(r)})); return Take(s); }
static std::string S_seps() { MsvcString s; memset(&s, 0, sizeof s); Call(0xb810a0, R(0, 0, 0, P(&s))); return Take(s); }
static int S_prev(const char* t, int i) { MsvcString s; Make(&s, t); return static_cast<int>(Call(0xb810d0, R(P(&s)), {static_cast<uint32_t>(i)})); }
static int S_next(const char* t, int i) { MsvcString s; Make(&s, t); return static_cast<int>(Call(0xb811c0, R(P(&s)), {static_cast<uint32_t>(i)})); }
static int __cdecl StubAtexit(void*) { return 0; }

static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }

#include "../gpgstr_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));
    HookJump(0xefdfec, reinterpret_cast<void*>(StubAtexit));     // the C runtime's atexit: nothing to run at exit here
    Call(0x1090050);                                             // the exe's start-up function for the word-separator string
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
