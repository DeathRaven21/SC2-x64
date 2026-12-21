// orig32_taskser.exe: runs tests/taskser_script.inc against the ORIGINAL task classes' reflection and save / load.
// The static objects of the original (type infos, serializer helpers) are built by calling their constructors, as
// the exe's static initialisers do. The test's task class is an original RType object (constructor 0xb5cb00) with
// CTask added as its base (0xb5c720), registered under a type descriptor of this file; its objects carry a vtable of
// this file with a run-time type record in front, so that the original's typeid finds that descriptor.
// The runner supplies file I/O, atexit, _vsnprintf and the CRT demangler's lock hooks.
// Instance counts use the original statistics tree.
#include "orig32.h"
#include "taskcounts.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void ScriptTaskGone(int id);
static int ScriptExec(int id, int* value);

struct TNode { TNode* mPrev; TNode* mNext; };
struct TStage { TNode mRunning, mWaiting; uint8_t mUnk10; };
struct TThread;
struct TTask { const void* vt; uint32_t unk4; uint8_t* destroyed; TThread* mThread; TTask* mNext; uint8_t mOwned; int mId, mValue; };
struct TThread { TNode node; void* weakHead; TStage* mStage; TTask* mTaskTop; int mPending; uint8_t mWaiting; };
struct TLink { TNode node; void* weakHead; void** owner; void* nextWeak; };
struct TEvent { const void* vt; uint8_t mSet; TNode mLinkages; };
struct ORef { uint32_t obj, type; };
struct OField { const char* name; uint32_t type; int offset, v; const char* desc; };
struct OType { uint32_t w[25]; };
struct OTypeDescriptor { uint32_t vt, spare; char name[20]; };
struct OLocator { uint32_t signature, offset, cdOffset; const OTypeDescriptor* type; uint32_t hierarchy; };
template <class T> static T* At(uint32_t va) { return reinterpret_cast<T*>(static_cast<uintptr_t>(va)); }
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; r.edi = edi; return r; }
static uint32_t Slot(uint32_t obj, int i) { return At<uint32_t>(*At<uint32_t>(obj))[i]; }

static int __cdecl StubAtexit(void*) { return 0; }
static size_t __cdecl HostFread(void* p, size_t s, size_t n, FILE* f) { return fread(p, s, n, f); }
static size_t __cdecl HostFwrite(const void* p, size_t s, size_t n, FILE* f) { return fwrite(p, s, n, f); }
static int __cdecl HostFeof(FILE* f) { return feof(f); }
static int __cdecl HostFerror(FILE* f) { return ferror(f); }
static int __cdecl HostVsnprintf(char* dest, size_t count, const char* format, va_list args) { return _vsnprintf(dest, count, format, args); }

static uint32_t g_typeVtable[11];
static OType g_taskType;
static uint32_t g_ctaskType, g_stageType, g_eventType;
static OTypeDescriptor g_descriptor = {0, 0, ".?AUTestTask@@"};
static const OLocator g_locator = {0, 0, 0, &g_descriptor, 0};

static void* __thiscall TaskDelete(TTask* t, int flags) {
    ScriptTaskGone(t->mId);
    Call(0x408150, R(0, P(t)));
    if (flags & 1) free(t);
    return t;
}
static int __thiscall TaskExecute(TTask* t) { return ScriptExec(t->mId, &t->mValue); }
static const void* const kTaskVtable[3] = {&g_locator, reinterpret_cast<const void*>(TaskDelete), reinterpret_cast<const void*>(TaskExecute)};
static const char* __thiscall TypeGetName(OType*) { return "TestTask"; }

static TTask* A_newTask(int id, int value) {
    TTask* t = static_cast<TTask*>(calloc(1, sizeof(TTask))); t->mId = id; t->mValue = value;
    Call(0x4080f0, R(0, 0, P(t), 0));
    t->vt = &kTaskVtable[1];
    return t;
}
static ORef* __cdecl TestTaskNew(ORef* out) { out->obj = P(A_newTask(0, 0)); out->type = P(&g_taskType); return out; }
static void __cdecl TestTaskDelete(void* p) { if (p) TaskDelete(static_cast<TTask*>(p), 1); }
static void __cdecl TestTaskSave(uint32_t a, TTask* t, int, void*) {
    ORef none{};
    Call(0xb66df0, R(a, 0, g_ctaskType), {P(t), P(&none)});
    Call(Slot(a, 9), R(0, a), {static_cast<uint32_t>(t->mId)}); Call(Slot(a, 9), R(0, a), {static_cast<uint32_t>(t->mValue)});
}
static void __cdecl TestTaskLoad(uint32_t a, TTask* t, int, void*) {
    ORef none{};
    Call(0xb66560, R(g_ctaskType, 0, a), {P(t), P(&none)});
    Call(Slot(a, 10), R(0, a), {P(&t->mId)}); Call(Slot(a, 10), R(0, a), {P(&t->mValue)});
}

static const char* kPath = "taskser_orig.tmp";
static void A_setup() {
    // type objects and serializer helpers, in the order of the static initialisers
    Call(0x406610); Call(0x4067d0); Call(0x406860); Call(0x406ca0); Call(0x4079c0);
    Call(0x407fc0); Call(0x408320); Call(0x4083b0); Call(0x408860); Call(0x408a30); Call(0x409050); Call(0x408bb0); Call(0x40a1e0);
    g_ctaskType = Call(0xb5c4a0, R(), {0x151d250});
    g_stageType = Call(0xb5c4a0, R(), {0x151d28c});
    g_eventType = Call(0xb5c4a0, R(), {0x151ce58});
    memcpy(g_typeVtable, At<uint32_t>(0x13a5f90), sizeof g_typeVtable);
    g_typeVtable[3] = P(reinterpret_cast<void*>(TypeGetName));
    Call(0xb5cb00, R(0, P(&g_taskType)));
    g_taskType.w[0] = P(g_typeVtable);
    OField base{At<const char>(0x133a9c4), g_ctaskType, 0, 0, nullptr};
    Call(0xb5c720, R(0, 0, P(&base)), {P(&g_taskType)});
    g_taskType.w[5] = P(reinterpret_cast<void*>(TestTaskSave)); g_taskType.w[7] = P(reinterpret_cast<void*>(TestTaskLoad));
    g_taskType.w[18] = P(reinterpret_cast<void*>(TestTaskNew)); g_taskType.w[20] = P(reinterpret_cast<void*>(TestTaskDelete));
    Call(0xb5c470, R(), {P(&g_descriptor), P(&g_taskType)});
    Call(0xb5c4a0, R(), {P(&g_descriptor)});
}
static TStage* A_newStage() { TStage* s = static_cast<TStage*>(calloc(1, sizeof(TStage))); Call(0x408d00, R(P(s))); return s; }
static void A_delStage(TStage* s) { Call(0x408d40, R(), {P(s)}); free(s); }
static TEvent* A_newEvent() { TEvent* e = static_cast<TEvent*>(calloc(1, sizeof(TEvent))); Call(0x406990, R(P(e))); return e; }
static void A_delEvent(TEvent* e) { Call(Slot(P(e), 0), R(0, P(e)), {0}); free(e); }
static TThread* A_newThread(TStage* s) { TThread* t = static_cast<TThread*>(calloc(1, sizeof(TThread))); Call(0x4084e0, R(0, 0, 0, P(s)), {P(t)}); return t; }
static void A_attach(TTask* t, TThread* th, bool owned) { Call(0x408780, R(P(t), P(th)), {owned ? 1u : 0u}); }
static TThread* A_stageNewThread(TStage* s, TTask* t, bool owned) { return At<TThread>(Call(0x408e30, R(0, 0, P(t), P(s)), {owned ? 1u : 0u})); }
static void A_startWait(TThread* th) { Call(0x4087f0, R(P(th))); }
static bool A_evWait(TEvent* e, TThread* th) { return Call(0x406ba0, R(P(th), 0, 0, P(e))) != 0; }
static void A_tick(TStage* s) { Call(0x408ec0, R(0, P(s))); }
static TThread* A_threadOf(TNode* n) { return reinterpret_cast<TThread*>(n); }
static TThread* A_linkThread(TNode* n) { TLink* l = reinterpret_cast<TLink*>(n); return l->owner ? reinterpret_cast<TThread*>(reinterpret_cast<char*>(l->owner) - 8) : nullptr; }
static TTask* A_top(TThread* th) { return th->mTaskTop; }
static TTask* A_next(TTask* t) { return t->mNext; }
static TThread* A_taskThread(TTask* t) { return t->mThread; }
static int A_taskCount() { return taskcounts32::Count(0x409980); }
static int A_threadCount() { return taskcounts32::Count(0x409ab0); }
static unsigned A_save(TStage** stages, int ns, TEvent** events, int ne, unsigned* size) {
    FILE* file = fopen(kPath, "wb"); uint32_t sp[2] = {P(file), 0};
    uint32_t w = P(calloc(1, 0x2c)); Call(0xb5b980, R(0, 0, w, P(sp)));
    for (int s = 0; s < ns; s++) { ORef r{P(stages[s]), g_stageType}; Call(0xb67050, R(P(&r), 0, 0, w)); }
    for (int s = 0; s < ns; s++) { ORef none{}; Call(0xb66df0, R(w, 0, g_stageType), {P(stages[s]), P(&none)}); }
    for (int e = 0; e < ne; e++) { ORef none{}; Call(0xb66df0, R(w, 0, g_eventType), {P(events[e]), P(&none)}); }
    Call(Slot(w, 16), R(0, w));
    Call(Slot(w, 0), R(0, w), {0}); free(At<void>(w)); fclose(file);
    FILE* f = fopen(kPath, "rb"); unsigned h = 2166136261u, n = 0; int c;
    while ((c = fgetc(f)) != EOF) { h = (h ^ static_cast<unsigned>(c)) * 16777619u; n++; }
    fclose(f); *size = n; return h;
}
static void A_load(TStage** stages, int ns, TEvent** events, int ne) {
    FILE* file = fopen(kPath, "rb"); uint32_t sp[2] = {P(file), 0};
    uint32_t r = P(calloc(1, 0x44)); Call(0xb5b340, R(0, 0, r, P(sp)));
    for (int s = 0; s < ns; s++) { ORef ref{P(stages[s]), g_stageType}; Call(0xb668c0, R(0, 0, 0, r), {P(&ref)}); }
    for (int s = 0; s < ns; s++) { ORef none{}; Call(0xb66560, R(g_stageType, 0, r), {P(stages[s]), P(&none)}); }
    for (int e = 0; e < ne; e++) { ORef none{}; Call(0xb66560, R(g_eventType, 0, r), {P(events[e]), P(&none)}); }
    Call(Slot(r, 0), R(0, r), {0}); free(At<void>(r)); fclose(file);
}
#include "../taskser_script.inc"
int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    setvbuf(stdout, nullptr, getenv("SC2_UNBUFFERED") ? _IONBF : _IOFBF, 1 << 16);
    HookJump(0xefdfec, reinterpret_cast<void*>(StubAtexit));
    HookJump(0xf04eea, reinterpret_cast<void*>(HostFread));
    HookJump(0xf01469, reinterpret_cast<void*>(HostFwrite));
    HookJump(0xf058f5, reinterpret_cast<void*>(HostFeof));
    HookJump(0xf05929, reinterpret_cast<void*>(HostFerror));
    HookJump(0xf21edc, reinterpret_cast<void*>(HostVsnprintf));
    taskcounts32::Prepare();
    return RunScript(argc > 1 ? atoi(argv[1]) : 3000);
}
