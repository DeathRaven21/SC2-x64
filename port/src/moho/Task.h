// Moho task system, core: literal 64-bit port of exe 0x406990 .. 0x408860 (events) and 0x4080f0 .. 0x408860
// (tasks and task threads). Class names come from the exe's RTTI (CTask, CTaskThread, CTaskStage, CTaskEvent,
// STaskEventLinkage, WeakPtr<T>); member and method names are descriptive.
//
// The model: a stage holds task threads (a list of running ones and a list of waiting ones). A thread is a stack of
// tasks; each tick the top task runs and says what happens next. An event is something a thread can wait for.
//
// Reflection and save / load of these classes: TaskReflect.cpp (TASK_RegisterReflection).
#pragma once
#include "gpg/DListNode.h"
#include <cstddef>
#include <cstdint>

namespace Moho {

using gpg::DListNode;

// Weak pointers: the target object carries the head of a chain of all weak pointers to it (mWeakHead, at +8 in the
// classes here); a weak pointer holds the address of that head field and the next weak pointer of the chain.
// When the target dies it walks the chain and clears every pointer.
struct WeakLink {
    WeakLink** mOwner = nullptr;                     // +0: &target->mWeakHead, or null
    WeakLink* mNext = nullptr;                       // +4
    // Takes this pointer out of its target's chain; mOwner and mNext keep their values (part of 0x406ab0).
    void UnlinkFromChain();
    // 0x4075c0 (eax = this, ecx = target object): points at another target's chain head, or at nothing.
    void Set(WeakLink** head);
};
// Clears every weak pointer of a chain (inlined in the destructors of the targets).
void WEAK_InvalidateAll(WeakLink*& head);

template <class T> struct WeakPtr : WeakLink {
    T* Get() const { return mOwner ? T::FromWeakHead(mOwner) : nullptr; }
    void Set(T* target) { WeakLink::Set(target ? &target->mWeakHead : nullptr); }
};

struct CTaskThread;
class CTask;

// 0x409980, 0x409ab0. The counters are the actual integer fields of the
// corresponding leaves in the engine's statistics tree.
int TaskInstanceCount();
int TaskThreadInstanceCount();

// 0x14 bytes in the original: {+0 running threads, +8 waiting threads, +0x10 a flag}.
struct CTaskStage {
    DListNode mRunning;
    DListNode mWaiting;
    bool mUnk10 = true;          // 0x408d00 (eax = this) is the constructor: both lists empty, this flag true

    CTaskStage() {}
    // 0x408d40 (stack = this): deletes every thread, then takes both list heads out of their rings.
    ~CTaskStage();
    // 0x408db0 (esi = this): clears the flag and deletes every thread, the running ones first.
    void DestroyThreads();
    // 0x408e30 (esi = task, edi = this, stack = owned): a new thread on this stage with the task on it; null for a
    // null task.
    CTaskThread* NewThread(CTask* task, bool owned);
    // 0x408ec0 (ecx = this): one tick of every running thread. A thread whose Execute returns -2 goes back to the
    // end of the list being worked through and runs again in the same call; -1 deletes the thread.
    void Tick();
};

// What CTask::Execute returns (see CTaskThread::Execute).
enum ETaskResult {
    kTaskAbortTick = -4,        // the thread's Execute returns -2 at once
    kTaskKillThread = -3,       // every task of the thread is removed
    kTaskWait = -2,             // the thread moves to its stage's waiting list
    kTaskDone = -1,             // this task is removed; the task below it runs in the same tick
    kTaskAgain = 0,             // the top task runs again in the same tick (unless the thread started waiting)
    // n >= 1: run again after n ticks (as the original computes it: 1 gives 1, larger n gives n - 1)
};

class CTask {                    // vtable 0x133a9f0, 0x18 bytes in the original
public:
    // 0x4080f0 (esi = this, edi = thread): with a thread, the task is pushed on its stack and owned by it.
    explicit CTask(CTaskThread* thread);
    // slot 0: 0x408130 (deleting) / 0x408150. Wakes the thread, removes the tasks stacked above this one and this
    // one from the stack, and tells a running Execute that the task is gone.
    virtual ~CTask();
    virtual int Execute() = 0;   // slot 1
    // 0x408210 (esi = this): removes (and deletes, when owned) the tasks stacked above this one.
    void RemoveTasksAbove();
    // 0x408250 (eax = this, ecx = ticks, stack = removeAbove): the thread runs again after `ticks`, leaves the
    // waiting list, and optionally loses the tasks above this one. Nothing happens without a thread.
    void Wake(int ticks, bool removeAbove);
    // 0x408780 (eax = task, ecx = thread, stack = owned): pushes the task on a thread's stack. A null task is allowed.
    static void Attach(CTask* task, CTaskThread* thread, bool owned);

    int mUnk4;                   // +4: not written by the constructor
    bool* mDestroyed = nullptr;  // +8: set while Execute runs; the destructor stores true through it
    CTaskThread* mThread = nullptr;   // +0xc
    CTask* mNext = nullptr;      // +0x10: the task below this one on the stack
    bool mOwned = false;         // +0x14: the thread deletes the task when it removes it
};

struct CTaskThread : DListNode { // 0x1c bytes in the original
    // 0x4084e0 (stack = this, edi = stage): joins the stage's running list.
    explicit CTaskThread(CTaskStage* stage);
    // 0x408980 (stack = this): the blank thread the loader makes: on no stage and on no list.
    struct Blank {};
    explicit CTaskThread(Blank);
    // 0x408570 (stack = this): removes all tasks, clears the weak pointers to the thread, leaves its list.
    ~CTaskThread();
    // 0x408620 (esi = this): removes all tasks and makes the thread runnable again.
    void RemoveAllTasks();
    // 0x408680 (eax = this): one tick. Returns 0 while the thread lives, -1 when it has no task left (also after
    // kTaskKillThread), -2 for kTaskAbortTick.
    int Execute();
    // 0x4087a0 (eax = this): removes the top task; false when there is none.
    bool PopTask();
    // 0x4087d0 (eax = this, ecx = task): takes a task out of the stack without deleting it. The task must be on it.
    void RemoveTask(CTask* task);
    // 0x4087f0 (eax = this) / 0x408830 (eax = this): to the stage's waiting list / back to its running list.
    void StartWaiting();
    void StopWaiting();
    static CTaskThread* FromWeakHead(WeakLink** head);   // the object whose mWeakHead this is (head - 8 in the original)

    WeakLink* mWeakHead = nullptr;    // +8
    CTaskStage* mStage;               // +0xc
    CTask* mTaskTop = nullptr;        // +0x10
    int mPending = 0;                 // +0x14: ticks until the top task runs again
    bool mWaiting = false;            // +0x18: on the stage's waiting list
};

// One thread waiting for one event. 0x14 bytes in the original.
struct STaskEventLinkage : DListNode {
    // 0x406ab0 (ecx = this): the destructor: out of the thread's weak chain, weak pointers to this cleared, out
    // of the event's list.
    ~STaskEventLinkage();
    static STaskEventLinkage* FromWeakHead(WeakLink** head);
    WeakLink* mWeakHead = nullptr;        // +8
    WeakPtr<CTaskThread> mThread;         // +0xc
};

class CTaskEvent {               // vtable 0x133a8fc, 0x10 bytes in the original
public:
    CTaskEvent() {}              // 0x406990 (eax = this)
    // slot 0: 0x4069b0 (deleting) / 0x4069f0: every waiting thread loses all its tasks.
    virtual ~CTaskEvent();
    // 0x406b10 (stack = this, set): with true, every waiting thread is woken (pending 0, back on the running
    // list) and the linkages are deleted. The flag is stored either way.
    void Set(bool set);
    // 0x406ba0 (edi = this, eax = thread): null when the event is set already; otherwise the thread starts
    // waiting and a new linkage for it is returned.
    STaskEventLinkage* Wait(CTaskThread* thread);

    bool mSet = false;           // +4
    DListNode mLinkages;         // +8
};

// Creates the reflection objects of the task classes (type infos, serializers, the WeakPtr and pointer types).
// In the original these are static objects built by the static initialisers 0x1062cd0 / 0x1062e10 .. 0x1062ef0; here
// the first call builds them, so that programs that do not use them keep the registry they had.
void TASK_RegisterReflection();

// Both targets place mWeakHead immediately after the two ring links.
// The x86 code subtracts 8. Use the native link size and avoid forming
// a member address through a null object.
inline STaskEventLinkage* STaskEventLinkage::FromWeakHead(WeakLink** head) {
    if (!head) return nullptr;
    return reinterpret_cast<STaskEventLinkage*>(reinterpret_cast<std::uintptr_t>(head) - sizeof(DListNode));
}
inline CTaskThread* CTaskThread::FromWeakHead(WeakLink** head) {
    if (!head) return nullptr;
    return reinterpret_cast<CTaskThread*>(reinterpret_cast<std::uintptr_t>(head) - sizeof(DListNode));
}

} // namespace Moho
