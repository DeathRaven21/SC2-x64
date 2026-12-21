// orig32_archive.exe: runs tests/archive_script.inc against the ORIGINAL gpg archives.
// The archives are the exe's binary archives, built in place by its constructors over a FILE of this process; the
// C runtime's fread / fwrite / feof / ferror / atexit of the original are pointed at this process's. Node types are
// original RType objects (constructor 0xb5cb00) with a GetName stand-in and this file's serializer functions.
#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static void* NodeAddr(int i);
static int NodeIndex(const void* p);
static void ScriptSave(int node, int version);
static int ScriptSaveArgs(int node, int version, bool* saveFields);
static int ScriptNew(int type);
static int ScriptLoadConstruct(int version, int* state, bool* loadFields);
static void ScriptLoad(int node, int version);
static void ScriptDelete(int node);

struct MsvcString { uint32_t proxy; union { char buf[16]; char* ptr; }; uint32_t size, res; };
struct ORef { uint32_t obj, type; };
struct OTracked { uint32_t obj, type, px, pn, state; uint8_t loadFields; };
struct OSaveResult { uint32_t state; uint8_t saveFields; };
struct OType { uint32_t w[25]; const char* name; };                      // 0x64 bytes of RType, then ours
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; r.edi = edi; return r; }

static uint32_t g_vtable[11];
static OType g_types[4];
static uint32_t g_w, g_r;                                                  // the archive objects
static FILE* g_file;
static const char* kPath = "archive_orig.tmp";
static uint32_t Slot(uint32_t obj, int i) { return At<uint32_t>(*At<uint32_t>(obj))[i]; }

static const char* __thiscall StubGetName(OType* t) { return t->name; }
static int __cdecl StubAtexit(void*) { return 0; }
static size_t __cdecl HostFread(void* p, size_t s, size_t n, FILE* f) { return fread(p, s, n, f); }
static size_t __cdecl HostFwrite(const void* p, size_t s, size_t n, FILE* f) { return fwrite(p, s, n, f); }
static int __cdecl HostFeof(FILE* f) { return feof(f); }
static int __cdecl HostFerror(FILE* f) { return ferror(f); }

static void __cdecl FnSave(uint32_t, void* obj, int version, void*) { ScriptSave(NodeIndex(obj), version); }
static void __cdecl FnSaveArgs(uint32_t, void* obj, int version, void*, OSaveResult* r) { bool save = true; r->state = static_cast<uint32_t>(ScriptSaveArgs(NodeIndex(obj), version, &save)); r->saveFields = save; }
static void __cdecl FnLoad(uint32_t, void* obj, int version, void*) { ScriptLoad(NodeIndex(obj), version); }
static void __cdecl FnLoadConstruct(uint32_t, int version, void*, OTracked* r) {
    int state = 0; bool load = true; int slot = ScriptLoadConstruct(version, &state, &load);
    r->obj = P(NodeAddr(slot)); r->type = P(&g_types[2]); r->state = static_cast<uint32_t>(state); if (!load) r->loadFields = 0;
}
template <int T> static ORef* __cdecl FnNew(ORef* out) { out->obj = P(NodeAddr(ScriptNew(T))); out->type = P(&g_types[T]); return out; }
static void __cdecl FnDelete(void* obj) { ScriptDelete(NodeIndex(obj)); }

static void A_setup() {
    static const char* const kNames[] = {"NodeA", "NodeB", "NodeWithArgs", "NodeNoNew"};
    memcpy(g_vtable, At<uint32_t>(0x13a5f90), sizeof g_vtable);
    g_vtable[3] = P(reinterpret_cast<void*>(StubGetName));
    for (int t = 0; t < 4; t++) {
        Call(0xb5cb00, R(0, P(&g_types[t])));
        g_types[t].w[0] = P(g_vtable); g_types[t].name = kNames[t];
        g_types[t].w[3] = static_cast<uint32_t>(3 + t);                                      // +0xc version
        g_types[t].w[5] = P(reinterpret_cast<void*>(FnSave)); g_types[t].w[7] = P(reinterpret_cast<void*>(FnLoad));   // +0x14, +0x1c
        g_types[t].w[20] = P(reinterpret_cast<void*>(FnDelete));                             // +0x50
        Call(0xb5cbe0, R(0, 0, P(&g_types[t])));                                             // enter the name
    }
    g_types[0].w[18] = P(reinterpret_cast<void*>(&FnNew<0>)); g_types[1].w[18] = P(reinterpret_cast<void*>(&FnNew<1>));   // +0x48
    g_types[2].w[4] = P(reinterpret_cast<void*>(FnSaveArgs)); g_types[2].w[6] = P(reinterpret_cast<void*>(FnLoadConstruct));   // +0x10, +0x18
}
static ORef Ref(int node, int type) { return ORef{node < 0 ? 0 : P(NodeAddr(node)), P(&g_types[type])}; }
static void A_openWrite() {
    g_file = fopen(kPath, "wb"); uint32_t sp[2] = {P(g_file), 0};
    g_w = P(calloc(1, 0x2c)); Call(0xb5b980, R(0, 0, g_w, P(sp)));
}
static void A_writeInt(int v) { Call(Slot(g_w, 9), R(0, g_w), {static_cast<uint32_t>(v)}); }
static void A_writeString(const char* s) { MsvcString m{}; Call(0x4058a0, R(0, P(&m)), {P(s)}); Call(Slot(g_w, 2), R(0, g_w), {P(&m)}); Call(0x4034a0, R(0, P(&m))); }
static void A_writePointer(int node, int type, int kind) { ORef r = Ref(node, type); Call(0xb66e90, R(0, 0, 0, g_w), {P(&r), static_cast<uint32_t>(kind), 0}); }
static void A_writeObject(int type, int node) { Call(0xb66df0, R(g_w, 0, P(&g_types[type])), {P(NodeAddr(node)), 0}); }
static void A_preRegister(int node, int type) { ORef r = Ref(node, type); Call(0xb67050, R(P(&r), 0, 0, g_w)); }
static void A_closeWrite() { Call(Slot(g_w, 16), R(0, g_w)); }
static int A_writeTypeCount() { return static_cast<int>(At<uint32_t>(g_w)[3]); }
static int A_writePointerCount() { return static_cast<int>(At<uint32_t>(g_w)[6]); }
static unsigned A_endWrite(unsigned* size) {
    Call(Slot(g_w, 0), R(0, g_w), {0}); free(At<void>(g_w)); fclose(g_file);
    FILE* f = fopen(kPath, "rb"); unsigned h = 2166136261u, n = 0; int c;
    while ((c = fgetc(f)) != EOF) { h = (h ^ static_cast<unsigned>(c)) * 16777619u; n++; }
    fclose(f); *size = n; return h;
}
static void A_openRead() {
    g_file = fopen(kPath, "rb"); uint32_t sp[2] = {P(g_file), 0};
    g_r = P(calloc(1, 0x44)); Call(0xb5b340, R(0, 0, g_r, P(sp)));
}
static void A_readInt(int* v) { Call(Slot(g_r, 10), R(0, g_r), {P(v)}); }
static std::string A_readString() { MsvcString m{}; m.res = 15; Call(Slot(g_r, 3), R(0, g_r), {P(&m)}); std::string s(m.res < 16 ? m.buf : m.ptr, m.size); Call(0x4034a0, R(0, P(&m))); return s; }
static int A_readPointer(int* state) { OTracked* p = At<OTracked>(Call(0xb66610, Regs{}, {g_r, 0})); *state = static_cast<int>(p->state); return NodeIndex(At<void>(p->obj)); }
static void A_readObject(int type, int node) { Call(0xb66560, R(P(&g_types[type]), 0, g_r), {P(NodeAddr(node)), 0}); }
static void A_preRegisterRead(int node, int type) { ORef r = Ref(node, type); Call(0xb668c0, R(0, 0, 0, g_r), {P(&r)}); }
static int A_readTypeCount() { return static_cast<int>((At<uint32_t>(g_r)[3] - At<uint32_t>(g_r)[2]) / 8); }
static int A_readPointerCount() { return static_cast<int>((At<uint32_t>(g_r)[7] - At<uint32_t>(g_r)[6]) / 0x14); }
static void A_endRead() { Call(Slot(g_r, 0), R(0, g_r), {0}); free(At<void>(g_r)); fclose(g_file); }

#include "../archive_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    HookJump(0xefdfec, reinterpret_cast<void*>(StubAtexit));
    HookJump(0xf04eea, reinterpret_cast<void*>(HostFread));
    HookJump(0xf01469, reinterpret_cast<void*>(HostFwrite));
    HookJump(0xf058f5, reinterpret_cast<void*>(HostFeof));
    HookJump(0xf05929, reinterpret_cast<void*>(HostFerror));
    return RunScript(argc > 1 ? atoi(argv[1]) : 3000);
}
