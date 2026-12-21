// Differential test script for the Moho task classes' reflection and save / load (exe 0x406610 .. 0x40b400) and the
// CTaskStage functions (0x408d40 .. 0x408ec0). Each case builds a small world (two stages, threads, tasks, two
// events with waiting threads), saves it through a binary archive, loads it into a second world, ticks both worlds
// and destroys them. The transcript shows both worlds after every step, the archive's size and hash, the order in
// which tasks are destroyed and the instance counts.
#include <cstdio>
#include <cstdint>
static uint32_t g_rng = 0x7a5c3e11u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static int Rn(int n) { return n > 0 ? static_cast<int>(Rnd() % static_cast<uint32_t>(n)) : 0; }
enum { kStages = 2, kEvents = 2 };
struct World { TStage* stages[kStages]; TEvent* events[kEvents]; };

static void ScriptTaskGone(int id) { printf(" ~%d", id); }
static int ScriptExec(int id, int* value) {
    int r = *value;
    printf(" x%d=%d", id, r);
    if (r <= -2 || r == 0) *value = 1;      // otherwise the same task would run for ever
    return r;
}
static void Locate(const World& w, TThread* th) {
    if (!th) { printf("null"); return; }
    for (int s = 0; s < kStages; s++)
        for (int l = 0; l < 2; l++) {
            TNode* head = l ? &w.stages[s]->mWaiting : &w.stages[s]->mRunning; int i = 0;
            for (TNode* n = head->mNext; n != head; n = n->mNext, i++) if (A_threadOf(n) == th) { printf("%d%c%d", s, l ? 'W' : 'R', i); return; }
        }
    printf("?");
}
static void Dump(const char* tag, const World& w) {
    printf(" %s{", tag);
    for (int s = 0; s < kStages; s++) {
        printf("S%d f%d", s, w.stages[s]->mUnk10 ? 1 : 0);
        for (int l = 0; l < 2; l++) {
            TNode* head = l ? &w.stages[s]->mWaiting : &w.stages[s]->mRunning;
            printf(" %c[", l ? 'W' : 'R');
            for (TNode* n = head->mNext; n != head; n = n->mNext) {
                TThread* th = A_threadOf(n);
                int si = -1; for (int k = 0; k < kStages; k++) if (th->mStage == w.stages[k]) si = k;
                printf("(p%d w%d s%d:", th->mPending, th->mWaiting ? 1 : 0, si);
                for (TTask* t = A_top(th); t; t = A_next(t)) printf(" %d/%d%c%c", t->mId, t->mValue, t->mOwned ? 'o' : 'u', A_taskThread(t) == th ? '+' : '-');
                printf(")");
            }
            printf("] ");
        }
    }
    for (int e = 0; e < kEvents; e++) {
        printf("E%d s%d:", e, w.events[e]->mSet ? 1 : 0);
        TNode* head = &w.events[e]->mLinkages;
        for (TNode* n = head->mNext; n != head; n = n->mNext) { printf(" "); Locate(w, A_linkThread(n)); }
        printf(" ");
    }
    printf("}");
}
static void NewWorld(World* w) { for (int s = 0; s < kStages; s++) w->stages[s] = A_newStage(); for (int e = 0; e < kEvents; e++) w->events[e] = A_newEvent(); }
static void DelWorld(World* w) { for (int e = 0; e < kEvents; e++) A_delEvent(w->events[e]); for (int s = 0; s < kStages; s++) A_delStage(w->stages[s]); }

static int RunScript(int cases) {
    A_setup();
    int nextId = 1;
    for (int id = 0; id < cases; id++) {
        printf("%d", id);
        World a; NewWorld(&a);
        TThread* threads[6]; int nThreads = 0;
        int wantThreads = Rn(6), wantTasks = Rn(9);
        for (int i = 0; i < wantThreads; i++) {
            TStage* st = a.stages[Rn(kStages)];
            if (Rn(4) == 0) threads[nThreads++] = A_stageNewThread(st, A_newTask(nextId++, Rn(8) - 4), Rn(4) != 0);
            else threads[nThreads++] = A_newThread(st);
            if (Rn(3) == 0) threads[nThreads - 1]->mPending = Rn(4);
        }
        if (nThreads) for (int i = 0; i < wantTasks; i++) A_attach(A_newTask(nextId++, Rn(8) - 4), threads[Rn(nThreads)], Rn(4) != 0);
        for (int i = 0; i < nThreads; i++) if (Rn(5) == 0) A_startWait(threads[i]);
        for (int e = 0; e < kEvents; e++) {
            if (Rn(6) == 0) { a.events[e]->mSet = true; continue; }
            if (nThreads) for (int k = Rn(3); k > 0; k--) A_evWait(a.events[e], threads[Rn(nThreads)]);
        }
        if (Rn(8) == 0) a.stages[Rn(kStages)]->mUnk10 = false;
        Dump("A", a);
        unsigned size = 0, hash = A_save(a.stages, kStages, a.events, kEvents, &size);
        printf(" save %u #%08x", size, hash);
        World b; NewWorld(&b);
        A_load(b.stages, kStages, b.events, kEvents);
        Dump("B", b);
        printf(" n%d/%d", A_taskCount(), A_threadCount());
        for (int t = Rn(3); t > 0; t--) {
            for (int s = 0; s < kStages; s++) { A_tick(a.stages[s]); A_tick(b.stages[s]); }
            Dump("a", a); Dump("b", b);
        }
        DelWorld(&a); DelWorld(&b);
        printf(" n%d/%d\n", A_taskCount(), A_threadCount());
    }
    printf("done %d cases\n", cases);
    return 0;
}
