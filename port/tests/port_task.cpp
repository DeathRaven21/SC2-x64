// port64_task.exe: runs tests/task_script.inc against the 64-bit port of the Moho task core.
#include "../src/moho/Task.h"
#include <cstdlib>
#include <new>
#include <utility>
#include <vector>
using namespace Moho;

static void ScriptTaskGone(int task);
static int ScriptExec(int task);

struct TestTask : CTask {
    int id;
    TestTask(int i, CTaskThread* thread) : CTask(thread), id(i) {}
    ~TestTask() override { ScriptTaskGone(id); }
    int Execute() override { return ScriptExec(id); }
};
struct TestThread : CTaskThread { int id; TestThread(int i, CTaskStage* s) : CTaskThread(s), id(i) {} };

static CTaskStage* g_stages = new CTaskStage[2];     // never destroyed: the stage destructor would delete the threads
static TestThread* g_threads[6];
static TestTask* g_tasks[12];
static CTaskEvent* g_events[3];

static void A_setup() { for (int e = 0; e < 3; e++) g_events[e] = new CTaskEvent; }
static void A_newThread(int id, int stage) { g_threads[id] = new TestThread(id, &g_stages[stage]); }
static void A_delThread(int id) { delete g_threads[id]; g_threads[id] = nullptr; }
static void A_newTask(int id, int thread) { g_tasks[id] = new TestTask(id, thread < 0 ? nullptr : g_threads[thread]); }
static void A_attach(int task, int thread, bool owned) { CTask::Attach(g_tasks[task], g_threads[thread], owned); }
static void A_delTask(int id) { delete g_tasks[id]; }
static int A_exec(int thread) { return g_threads[thread]->Execute(); }
static void A_wake(int task, int ticks, bool above) { g_tasks[task]->Wake(ticks, above); }
static bool A_pop(int thread) { return g_threads[thread]->PopTask(); }
static void A_removeTask(int thread, int task) { g_threads[thread]->RemoveTask(g_tasks[task]); }
static void A_startWait(int thread) { g_threads[thread]->StartWaiting(); }
static void A_stopWait(int thread) { g_threads[thread]->StopWaiting(); }
static void A_removeAll(int thread) { g_threads[thread]->RemoveAllTasks(); }
static bool A_evWait(int e, int thread) { return g_events[e]->Wait(g_threads[thread]) != nullptr; }
static void A_evSet(int e, bool set) { g_events[e]->Set(set); }
static void A_evReset(int e) { delete g_events[e]; g_events[e] = new CTaskEvent; }
static int A_taskCount() { return TaskInstanceCount(); }
static int A_threadCount() { return TaskThreadInstanceCount(); }

static std::vector<int> V_stageList(int stage, bool waiting) {
    std::vector<int> ids; DListNode* head = waiting ? &g_stages[stage].mWaiting : &g_stages[stage].mRunning;
    for (DListNode* n = head->mNext; n != head; n = n->mNext) ids.push_back(static_cast<TestThread*>(n)->id);
    return ids;
}
static void V_thread(int id, int* pending, bool* waiting) { *pending = g_threads[id]->mPending; *waiting = g_threads[id]->mWaiting; }
static std::vector<std::pair<int, bool> > V_stack(int id) {
    std::vector<std::pair<int, bool> > s;
    for (CTask* t = g_threads[id]->mTaskTop; t; t = t->mNext) s.push_back(std::make_pair(static_cast<TestTask*>(t)->id, t->mOwned));
    return s;
}
static int V_taskThread(int task) { CTaskThread* t = g_tasks[task]->mThread; return t ? static_cast<TestThread*>(t)->id : -1; }
static std::vector<int> V_event(int e, bool* set) {
    std::vector<int> ids; *set = g_events[e]->mSet; DListNode* head = &g_events[e]->mLinkages;
    for (DListNode* n = head->mNext; n != head; n = n->mNext) { CTaskThread* t = static_cast<STaskEventLinkage*>(n)->mThread.Get(); ids.push_back(t ? static_cast<TestThread*>(t)->id : -1); }
    return ids;
}

#include "task_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
