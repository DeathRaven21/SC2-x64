// orig32_task.exe: runs tests/task_script.inc against the ORIGINAL Moho task core.
// Objects are built in place with the original constructors. A task gets a vtable of this file ({deleting
// destructor, Execute}) after the original constructor ran; the destructor entry reports to the script and then runs
// the original destructor 0x408150. Both instance-count lookups run through the engine's statistics tree.
#include "orig32.h"
#include "taskcounts.h"
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

static void ScriptTaskGone(int task);
static int ScriptExec(int task);

struct ONode { ONode* prev; ONode* next; };
struct OStage { ONode running, waiting; uint8_t flag; };
struct OTask; struct OThread;
struct OTask { const void* vt; uint32_t unk4; uint8_t* destroyed; OThread* thread; OTask* next; uint8_t owned; int id; };
struct OThread { ONode node; void* weakHead; OStage* stage; OTask* top; int pending; uint8_t waiting; int id; };
struct OLink { ONode node; void* weakHead; void** owner; void* nextWeak; };
struct OEvent { const void* vt; uint8_t set; ONode links; };

static OStage g_stages[2];
static OThread* g_threads[6];
static OTask* g_tasks[12];
static OEvent g_events[3];
static Regs R(uint32_t eax = 0, uint32_t ecx = 0, uint32_t esi = 0, uint32_t edi = 0) { Regs r{}; r.eax = eax; r.ecx = ecx; r.esi = esi; r.edi = edi; return r; }

static void* __thiscall TaskDelete(OTask* t, int flags) {
    ScriptTaskGone(t->id);
    Call(0x408150, R(0, P(t)));
    if (flags & 1) free(t);
    return t;
}
static int __thiscall TaskExecute(OTask* t) { return ScriptExec(t->id); }
static const void* const kTaskVtable[2] = {reinterpret_cast<const void*>(TaskDelete), reinterpret_cast<const void*>(TaskExecute)};

static void A_setup() {
    for (int s = 0; s < 2; s++) Call(0x408d00, R(P(&g_stages[s])));
    for (int e = 0; e < 3; e++) Call(0x406990, R(P(&g_events[e])));
}
static void A_newThread(int id, int stage) {
    OThread* t = static_cast<OThread*>(calloc(1, sizeof(OThread))); t->id = id; g_threads[id] = t;
    Call(0x4084e0, R(0, 0, 0, P(&g_stages[stage])), {P(t)});
}
static void A_delThread(int id) { Call(0x408570, R(), {P(g_threads[id])}); free(g_threads[id]); g_threads[id] = nullptr; }
static void A_newTask(int id, int thread) {
    OTask* t = static_cast<OTask*>(calloc(1, sizeof(OTask))); t->id = id; g_tasks[id] = t;
    Call(0x4080f0, R(0, 0, P(t), thread < 0 ? 0 : P(g_threads[thread])));
    t->vt = kTaskVtable;
}
static void A_attach(int task, int thread, bool owned) { Call(0x408780, R(P(g_tasks[task]), P(g_threads[thread])), {owned ? 1u : 0u}); }
static void A_delTask(int id) { TaskDelete(g_tasks[id], 1); }
static int A_exec(int thread) { return static_cast<int>(Call(0x408680, R(P(g_threads[thread])))); }
static void A_wake(int task, int ticks, bool above) { Call(0x408250, R(P(g_tasks[task]), static_cast<uint32_t>(ticks)), {above ? 1u : 0u}); }
static bool A_pop(int thread) { return (Call(0x4087a0, R(P(g_threads[thread]))) & 0xff) != 0; }
static void A_removeTask(int thread, int task) { Call(0x4087d0, R(P(g_threads[thread]), P(g_tasks[task]))); }
static void A_startWait(int thread) { Call(0x4087f0, R(P(g_threads[thread]))); }
static void A_stopWait(int thread) { Call(0x408830, R(P(g_threads[thread]))); }
static void A_removeAll(int thread) { Call(0x408620, R(0, 0, P(g_threads[thread]))); }
static bool A_evWait(int e, int thread) { return Call(0x406ba0, R(P(g_threads[thread]), 0, 0, P(&g_events[e]))) != 0; }
static void A_evSet(int e, bool set) { Call(0x406b10, R(), {P(&g_events[e]), set ? 1u : 0u}); }
static void A_evReset(int e) { Call(0x4069f0, R(0, P(&g_events[e]))); Call(0x406990, R(P(&g_events[e]))); }
static int A_taskCount() { return taskcounts32::Count(0x409980); }
static int A_threadCount() { return taskcounts32::Count(0x409ab0); }

static std::vector<int> V_stageList(int stage, bool waiting) {
    std::vector<int> ids; ONode* head = waiting ? &g_stages[stage].waiting : &g_stages[stage].running;
    for (ONode* n = head->next; n != head; n = n->next) ids.push_back(reinterpret_cast<OThread*>(n)->id);
    return ids;
}
static void V_thread(int id, int* pending, bool* waiting) { *pending = g_threads[id]->pending; *waiting = g_threads[id]->waiting != 0; }
static std::vector<std::pair<int, bool> > V_stack(int id) {
    std::vector<std::pair<int, bool> > s;
    for (OTask* t = g_threads[id]->top; t; t = t->next) s.push_back(std::make_pair(t->id, t->owned != 0));
    return s;
}
static int V_taskThread(int task) { OThread* t = g_tasks[task]->thread; return t ? t->id : -1; }
static std::vector<int> V_event(int e, bool* set) {
    std::vector<int> ids; *set = g_events[e].set != 0; ONode* head = &g_events[e].links;
    for (ONode* n = head->next; n != head; n = n->next) { OLink* l = reinterpret_cast<OLink*>(n); ids.push_back(l->owner ? reinterpret_cast<OThread*>(reinterpret_cast<char*>(l->owner) - 8)->id : -1); }
    return ids;
}

#include "../task_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    taskcounts32::Prepare();
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
