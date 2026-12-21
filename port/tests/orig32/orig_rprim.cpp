// orig32_rprim.exe: runs tests/rprim_script.inc against the ORIGINAL built-in gpg types. The type objects are
// made by the exe's own static initialisers and used through their own virtual tables.
#include "classic_locale.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct ORef { uint32_t obj, type; };
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static Regs R(uint32_t eax = 0, uint32_t ecx = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; return r; }
static const uint32_t kStaticInit[17] = {0xb5cff0, 0xb5d110, 0xb5d330, 0xb5d550, 0xb5d770, 0xb5d990, 0xb5dbb0, 0xb5ddd0, 0xb5dff0, 0xb5e210,
                                         0xb5e520, 0xb5e800, 0xb5ea60, 0xb5ec70, 0xb5edb0, 0xb5ad30, 0xb5ae60};
static uint32_t g_type[17];
static uint32_t Slot(int k, int i) { return At<uint32_t>(*At<uint32_t>(g_type[k]))[i]; }
static std::string Take(MsvcString* s) { std::string out(s->res < 16 ? s->buf : s->ptr, s->size); Call(0x4034a0, R(0, P(s))); return out; }

static const char* B_name(int k) { return At<const char>(Call(Slot(k, 3), R(0, g_type[k]))); }
static int B_size(int k) { return static_cast<int>(At<uint32_t>(g_type[k])[2]); }
static int B_funcs(int k) { int m = 0; for (int i = 0; i < 6; i++) if (At<uint32_t>(g_type[k] + 0x48)[i]) m |= 1 << i; return m; }
static int B_nBases(int k) { return static_cast<int>((At<uint32_t>(g_type[k])[12] - At<uint32_t>(g_type[k])[11]) / 0x14); }
static int B_set(int k, const char* text, unsigned char* out) { ORef r{P(out), g_type[k]}; return Call(Slot(k, 5), R(0, g_type[k]), {P(&r), P(text)}) & 0xff; }
static std::string B_get(int k, const unsigned char* in) { ORef r{P(in), g_type[k]}; MsvcString s{}; s.res = 15; Call(Slot(k, 4), R(0, g_type[k]), {P(&s), P(&r)}); return Take(&s); }
static std::string B_string(const char* text) {
    MsvcString v{}; Call(0x4058a0, R(0, P(&v)), {P("old")});
    ORef r{P(&v), g_type[12]}; Call(Slot(12, 5), R(0, g_type[12]), {P(&r), P(text)});
    MsvcString s{}; s.res = 15; Call(Slot(12, 4), R(0, g_type[12]), {P(&s), P(&r)});
    Call(0x4034a0, R(0, P(&v)));
    return Take(&s);
}

using Ref = ORef;
static Ref B_new(int k) {
    Ref result{};
    auto ptr=Call(0xb5cd20,{0,g_type[k],0,0,P(&result)});
    if (ptr!=P(&result) || result.type!=g_type[k] || !result.obj) std::abort();
    return result;
}
static void B_delete(const Ref& r) { Call(0xb5ec50,{0,P(&r)}); }
static Ref B_call(int k, int op, void* place = nullptr, Ref* src = nullptr) {
    const auto fn = At<uint32_t>(g_type[k] + 0x48)[op];
    Ref out{};
    switch (op) {
    case 0: Call(fn, {}, {P(&out)}); break;
    case 1: Call(fn, {}, {P(&out), P(src)}); break;
    case 3: Call(fn, {}, {P(&out), P(place)}); break;
    case 4: Call(fn, {}, {P(&out), P(place), P(src)}); break;
    default: Call(fn, {}, {P(place)}); return {};
    }
    if (out.type != g_type[k]) abort();
    return out;
}
static void* B_ptr(Ref r) { return At<void>(r.obj); }
#include "../rprim_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    ClassicLocale32 locale;
    // The base-only constructor must use the same address as the complete
    // static initializer, with a different vtable and empty RType state.
    const uint32_t baseInit[] = {0,0xb5d220,0xb5d440,0xb5d660,0xb5d880,0xb5daa0,0xb5dcc0,
        0xb5dee0,0xb5e100,0xb5e320,0xb5e600,0xb5e8e0,0xb5eb40};
    uint32_t baseSlots[10][6]{};
    for (int k = 0; k < 17; ++k) {
        uint32_t base = k >= 1 && k <= 12 ? Call(baseInit[k]) : 0;
        uint32_t table = base ? *At<uint32_t>(base) : 0;
        if (base) {
            if (!table) return 4;
            for (unsigned i = 4; i <= 0x60; ++i) if (*At<uint8_t>(base+i)) return 5;
        }
        if (k>=1 && k<=9) {
            // Exercise the base-only virtual Init, then verify that the
            // complete constructor installs exactly the same six functions.
            auto init=At<uint32_t>(table)[9];
            if (init!=0xb5f540u+(k-1)*0x110u) return 7;
            Call(init,R(0,base));
            std::memcpy(baseSlots[k],At<void>(base+0x48),sizeof(baseSlots[k]));
            if (*At<uint32_t>(base+8)!=0) return 8;
        }
        g_type[k] = Call(kStaticInit[k]);
        if (base && (base != g_type[k] || table == *At<uint32_t>(base))) return 6;
    }
    for (int k = 0; k < 13; k++) Call(Slot(k, 9), R(0, g_type[k]));                // Init (ends in Finish)
    Call(0xb5c4a0, R(), {0x151caa8}); Call(0xb5c4a0, R(), {0x151ca8c});            // RType and RObject: by lookup, as RType's Init looks RObject up
    if (Call(0xb5c4a0, {}, {0x15742f0}) != g_type[15] || Call(0xb5c4a0, {}, {0x152d730}) != g_type[16]) return 3;
    for (int k=1;k<=9;++k)
        if (std::memcmp(baseSlots[k],At<void>(g_type[k]+0x48),sizeof(baseSlots[k]))) return 9;
    if (baseSlots[3][5]!=0xb62750) return 10;
    int result = RunScript(argc > 1 ? atoi(argv[1]) : 20000);
    if (*At<uint32_t>(0x18f81d0)!=g_type[3]) return 11; // FromRef<int> cache
    for (int k : {15, 16}) Call(Slot(k, 2), R(0, g_type[k]), {0});
    return result;
}
