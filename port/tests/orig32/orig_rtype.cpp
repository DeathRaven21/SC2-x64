// orig32_rtype.exe: runs tests/rtype_script.inc against the ORIGINAL gpg reflection core.
// Types are 0x64-byte objects built by the original RType constructor (0xb5cb00) and given a copy of the original
// RType virtual table in which only GetName (pure in the original) and Init are replaced by counters of this file.
// type_info objects are fabricated in the MSVC layout {vtable, data, decorated name}.
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct OField { uint32_t name, type, offset, v, desc; };                                  // 0x14 bytes
struct OVec { uint32_t proxy; OField* first; OField* last; OField* end; };
struct OType {
    uint32_t vt; uint8_t started, finished, pad[2]; uint32_t ints[8]; OVec bases; OVec fields; uint32_t funcs[6]; uint32_t b60;
    const char* name; int inits;                                                           // ours, after the 0x64 bytes
};
struct OTypeInfo { uint32_t vt, data; char name[24]; };
struct ORef { uint32_t obj, type; };
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; return r; }

static const char* __thiscall StubGetName(OType* t) { return t->name; }
static void __thiscall StubInit(OType* t) { t->inits++; }
static int __cdecl StubAtexit(void*) { return 0; }
static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }

static uint32_t g_vtable[11];
static OType* g_types[20];
static OTypeInfo g_infos[20];
static int g_count = 0;
static char g_object[4096];

static int Index(uint32_t t) { for (int i = 0; i < g_count; i++) if (P(g_types[i]) == t) return i; return -1; }
static void T_new(int i, const char* name) {
    OType* t = static_cast<OType*>(calloc(1, sizeof(OType)));
    Call(0xb5cb00, R(0, P(t)));
    t->vt = P(g_vtable); t->name = name; g_types[i] = t; if (i >= g_count) g_count = i + 1;
    g_infos[i].vt = 0; g_infos[i].data = 0; snprintf(g_infos[i].name, sizeof g_infos[i].name, ".?AU?$Tag@$0%c@@@", 'A' + (i * 7) % 20);
}
static void T_registerSelf(int) { Call(0xb5ec70); Call(0xb5edb0); }                    // the exe's static initialisers of the RType and RObject types
static void T_register(int i) { Call(0xb5c470, R(), {P(&g_infos[i]), P(g_types[i])}); }
static int T_lookup(int i) { return Index(Call(0xb5c4a0, R(), {P(&g_infos[i])})); }
static int T_inits(int i) { return g_types[i]->inits; }
static int T_flags(int i) { return (g_types[i]->started ? 1 : 0) | (g_types[i]->finished ? 2 : 0); }
static void T_addField(int i, const char* name, int type, int offset, int v) {
    OField f{P(name), P(g_types[type]), static_cast<uint32_t>(offset), static_cast<uint32_t>(v), 0};
    Call(0x410bb0, R(P(&g_types[i]->fields)), {P(&f)});                                    // vector<RField>::push_back, eax = vector
}
static void T_finish(int i) { Call(At<uint32_t>(g_types[i]->vt)[10], R(0, P(g_types[i]))); }
static void T_addBase(int i, int base, int offset) {
    OField b{0, P(g_types[base]), static_cast<uint32_t>(offset), 0, 0};
    Call(0xb5c720, R(0, 0, P(&b)), {P(g_types[i])});
}
static int T_nBases(int i) { return static_cast<int>(g_types[i]->bases.last - g_types[i]->bases.first); }
static int T_nFields(int i) { return static_cast<int>(g_types[i]->fields.last - g_types[i]->fields.first); }
static void T_base(int i, int k, int* type, int* offset, int* v) { const OField& f = g_types[i]->bases.first[k]; *type = Index(f.type); *offset = static_cast<int>(f.offset); *v = static_cast<int>(f.v); }
static const char* T_fieldAt(int i, int k, int* type, int* offset, int* v) { const OField& f = g_types[i]->fields.first[k]; *type = Index(f.type); *offset = static_cast<int>(f.offset); *v = static_cast<int>(f.v); return At<const char>(f.name); }
static int T_field(int i, const char* name, int* offset) {
    uint32_t f = Call(0xb5c7c0, R(P(g_types[i])), {P(name)}); if (!f) return -1;
    *offset = static_cast<int>(At<OField>(f)->offset); return static_cast<int>(At<OField>(f) - g_types[i]->fields.first);
}
static int T_derived(int i, int j, int* offset) { return Call(0xb5cc70, R(0, P(g_types[i])), {P(g_types[j]), P(offset)}) & 0xff; }
static int T_upcast(int i, int objOff, int j, int* outType) {
    ORef src{objOff < 0 ? 0 : P(g_object + objOff), P(g_types[i])}, out{0x55555555, 0x55555555};
    Call(0xb5ca20, R(), {P(&out), P(&src), P(g_types[j])});
    *outType = Index(out.type); return out.obj ? static_cast<int>(out.obj - P(g_object)) : -1;
}
static int T_byName(const char* name) { return Index(Call(0xb5c9c0, R(), {P(name)})); }
static int T_namedCount() { return static_cast<int>(Call(0xb5ca00)); }
static int T_listCount() { uint32_t* v = At<uint32_t>(Call(0xb5c960)); return static_cast<int>((v[2] - v[1]) / 4); }
static int T_at(int k) { return Index(Call(0xb5ca10, R(), {static_cast<uint32_t>(k)})); }
static std::string T_lexical(int i) {
    ORef r{P(g_object), P(g_types[i])}; MsvcString s{}; s.res = 15;
    Call(At<uint32_t>(g_types[i]->vt)[4], R(0, P(g_types[i])), {P(&s), P(&r)});
    std::string out(s.res < 16 ? s.buf : s.ptr, s.size);
    Call(0x4034a0, R(0, P(&s)));
    return out;
}
static int T_setLexical(int i) { ORef r{0, 0}; return Call(At<uint32_t>(g_types[i]->vt)[5], R(0, P(g_types[i])), {P(&r), P("x")}) & 0xff; }
static int T_selfRef(int i, int* type) { ORef r{0, 0}; Call(At<uint32_t>(g_types[i]->vt)[1], R(0, P(g_types[i])), {P(&r)}); *type = Index(r.type); return r.obj == P(g_types[i]); }
static int T_nullSlots(int i) {
    uint32_t* vt = At<uint32_t>(g_types[i]->vt); Regs r = R(0, P(g_types[i]));
    return (Call(vt[6], r) ? 1 : 0) | (Call(vt[7], r) ? 2 : 0) | (Call(vt[8], r) ? 4 : 0);
}

#include "../rtype_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));
    HookJump(0xefdfec, reinterpret_cast<void*>(StubAtexit));
    memcpy(g_vtable, At<uint32_t>(0x13a5f90), sizeof g_vtable);
    g_vtable[3] = P(reinterpret_cast<void*>(StubGetName));
    g_vtable[9] = P(reinterpret_cast<void*>(StubInit));
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
