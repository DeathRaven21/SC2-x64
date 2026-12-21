// Differential test script for the Moho task core (exe 0x406990 .. 0x406c40 events, 0x4080f0 .. 0x408860 tasks and
// task threads). Random operations on 2 stages, 6 threads, 12 tasks and 3 events; after every operation the whole
// state is printed (lists, stacks, flags, instance counts).
// The including file provides the A_ (operations) and V_ (views) adapters and calls ScriptExec / ScriptTaskGone.
// Not covered: a task whose Execute returns "done" after destroying itself (the original then reads freed
// memory), tasks destroying other threads from inside Execute, and the reflection / save-load glue.
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

static uint32_t g_rng = 0x7a51c0deu;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }

enum { kStages = 2, kThreads = 6, kTasks = 12, kEvents = 3 };
static bool g_threadLive[kThreads], g_taskLive[kTasks];
static int g_execDepth = 0;

// Called by the adapters when a task object is destroyed (by the script or by the task code).
static void ScriptTaskGone(int task) { printf(" gone(%d)", task); g_taskLive[task] = false; }
// Called by the adapters from the task's Execute.
static int ScriptExec(int task) {
    static const int kResults[] = {-4, -3, -2, -1, -1, -1, 0, 0, 1, 2, 3, 5};
    int result = kResults[Rn(12)];
    printf(" exec(%d)", task);
    g_execDepth++;
    int extra = Rn(10);
    if (extra == 0) {                            // the task destroys itself while running
        A_delTask(task);
        if (result == -1) result = 0;
    } else if (extra == 1) {                     // the task wakes itself
        int ticks = Rn(4); bool above = Rn(2) != 0;
        printf(" wake(%d,%d)", ticks, above);
        A_wake(task, ticks, above);
    } else if (extra == 2 && g_execDepth == 1) { // the task starts another task on top of itself
        int thread = V_taskThread(task);
        for (int t = 0; t < kTasks && thread >= 0; t++) if (!g_taskLive[t]) { printf(" push(%d)", t); g_taskLive[t] = true; A_newTask(t, thread); break; }
    }
    g_execDepth--;
    printf("=%d", result);
    return result;
}

static void Dump() {
    for (int s = 0; s < kStages; s++)
        for (int w = 0; w < 2; w++) {
            printf(" %c%d[", w ? 'w' : 'r', s);
            std::vector<int> ids = V_stageList(s, w != 0);
            for (size_t i = 0; i < ids.size(); i++) printf(i ? ",%d" : "%d", ids[i]);
            printf("]");
        }
    for (int t = 0; t < kThreads; t++) {
        if (!g_threadLive[t]) continue;
        int pending = 0; bool waiting = false;
        V_thread(t, &pending, &waiting);
        printf(" T%d(p%d%s:", t, pending, waiting ? "w" : "");
        std::vector<std::pair<int, bool> > stack = V_stack(t);
        for (size_t i = 0; i < stack.size(); i++) printf(i ? ",%d%s" : "%d%s", stack[i].first, stack[i].second ? "o" : "");
        printf(")");
    }
    for (int e = 0; e < kEvents; e++) {
        bool set = false;
        std::vector<int> ids = V_event(e, &set);
        printf(" E%d(%d:", e, set);
        for (size_t i = 0; i < ids.size(); i++) printf(i ? ",%d" : "%d", ids[i]);
        printf(")");
    }
    printf(" n=%d/%d\n", A_taskCount(), A_threadCount());
}

static int PickThread() { int live[kThreads], n = 0; for (int t = 0; t < kThreads; t++) if (g_threadLive[t]) live[n++] = t; return n ? live[Rn(n)] : -1; }
static int PickTask() { int live[kTasks], n = 0; for (int t = 0; t < kTasks; t++) if (g_taskLive[t]) live[n++] = t; return n ? live[Rn(n)] : -1; }

static int RunScript(int cases) {
    if (getenv("SC2_UNBUFFERED")) setvbuf(stdout, nullptr, _IONBF, 0);
    A_setup();
    for (int id = 0; id < cases; id++) {
        int op = Rn(20), thread = PickThread(), task = PickTask();
        printf("%d", id);
        if (op < 2) {
            int slot = -1; for (int t = 0; t < kThreads; t++) if (!g_threadLive[t]) { slot = t; break; }
            if (slot >= 0) { int stage = Rn(kStages); printf(" newThread(%d,s%d)", slot, stage); g_threadLive[slot] = true; A_newThread(slot, stage); }
        } else if (op == 2) {
            if (thread >= 0) { printf(" delThread(%d)", thread); A_delThread(thread); g_threadLive[thread] = false; }
        } else if (op < 6) {
            int slot = -1; for (int t = 0; t < kTasks; t++) if (!g_taskLive[t]) { slot = t; break; }
            if (slot >= 0) { int on = Rn(4) ? thread : -1; printf(" newTask(%d,%d)", slot, on); g_taskLive[slot] = true; A_newTask(slot, on); }
        } else if (op == 6) {
            if (task >= 0 && thread >= 0 && V_taskThread(task) < 0) { bool owned = Rn(2) != 0; printf(" attach(%d,%d,%d)", task, thread, owned); A_attach(task, thread, owned); }
        } else if (op == 7) {
            if (task >= 0) { printf(" delTask(%d)", task); A_delTask(task); }
        } else if (op < 13) {
            if (thread >= 0) { printf(" run(%d)", thread); int r = A_exec(thread); printf(" ->%d", r); }
        } else if (op == 13) {
            if (task >= 0) { int ticks = Rn(5); bool above = Rn(2) != 0; printf(" wake(%d,%d,%d)", task, ticks, above); A_wake(task, ticks, above); }
        } else if (op == 14) {
            if (thread >= 0) { printf(" pop(%d)", thread); bool r = A_pop(thread); printf(" ->%d", r); }
        } else if (op == 15) {
            if (thread >= 0) {
                std::vector<std::pair<int, bool> > stack = V_stack(thread);
                if (!stack.empty()) { int which = stack[static_cast<size_t>(Rn(static_cast<int>(stack.size())))].first; printf(" remove(%d,%d)", thread, which); A_removeTask(thread, which); }
            }
        } else if (op == 16) {
            if (thread >= 0) { int k = Rn(3); printf(" %s(%d)", k == 0 ? "wait" : k == 1 ? "unwait" : "removeAll", thread); if (k == 0) A_startWait(thread); else if (k == 1) A_stopWait(thread); else A_removeAll(thread); }
        } else if (op < 19) {
            if (thread >= 0) { int e = Rn(kEvents); printf(" evWait(%d,%d)", e, thread); bool r = A_evWait(e, thread); printf(" ->%d", r); }
        } else {
            int e = Rn(kEvents), k = Rn(4);
            if (k < 2) { printf(" evSet(%d,1)", e); A_evSet(e, true); }
            else if (k == 2) { printf(" evSet(%d,0)", e); A_evSet(e, false); }
            else { printf(" evReset(%d)", e); A_evReset(e); }
        }
        Dump();
    }
    printf("done %d cases\n", cases);
    return 0;
}
