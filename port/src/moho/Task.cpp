// Moho task system, core: literal 64-bit port. See Task.h.
#include "Task.h"
#include "InstanceCounter.h"

namespace Moho {

namespace {
InstanceCounter tasks{"class Moho::CTask"};                 // 0x18c9778
InstanceCounter taskThreads{"class Moho::CTaskThread"};     // 0x18c977c
} // namespace

int TaskInstanceCount() { return tasks.Update(0); }
int TaskThreadInstanceCount() { return taskThreads.Update(0); }

// ---------------------------------------------------------------------------------------------------------------
// Weak pointers

void WeakLink::UnlinkFromChain() {
    if (!mOwner) return;
    WeakLink** p = mOwner;
    while (*p != this) p = &(*p)->mNext;
    *p = mNext;
}

void WeakLink::Set(WeakLink** head) {
    if (head == mOwner) return;
    UnlinkFromChain();
    mOwner = head;
    if (head) {
        mNext = *head;
        *head = this;
    } else {
        mNext = nullptr;
    }
}

void WEAK_InvalidateAll(WeakLink*& head) {
    while (head) {
        WeakLink* w = head;
        head = w->mNext;
        w->mOwner = nullptr;
        w->mNext = nullptr;
    }
}

// ---------------------------------------------------------------------------------------------------------------
// CTask

CTask::CTask(CTaskThread* thread) {
    tasks.Update(1);
    if (thread) {
        mOwned = true;
        mThread = thread;
        mNext = thread->mTaskTop;
        thread->mTaskTop = this;
    }
}

CTask::~CTask() {
    if (mThread) {
        mThread->mPending = 0;
        if (mThread->mWaiting) {
            mThread->MoveToTailOf(&mThread->mStage->mRunning);
            mThread->mWaiting = false;
        }
        RemoveTasksAbove();
        CTask** p = &mThread->mTaskTop;
        while (*p != this) p = &(*p)->mNext;
        *p = mNext;
        mNext = nullptr;
        mThread = nullptr;
    }
    if (mDestroyed) *mDestroyed = true;
    tasks.Update(-1);
}

void CTask::RemoveTasksAbove() {
    if (!mThread) return;
    while (mThread->mTaskTop != this) {
        CTask* top = mThread->mTaskTop;
        if (top) {
            mThread->mTaskTop = top->mNext;
            top->mNext = nullptr;
            top->mThread = nullptr;
            if (top->mOwned) delete top;
        }
        // with an empty stack the original spins here for ever as well (this task was not on its thread's stack)
    }
}

void CTask::Wake(int ticks, bool removeAbove) {
    CTaskThread* thread = mThread;
    if (!thread) return;
    thread->mPending = ticks;
    if (thread->mWaiting) {
        thread->MoveToTailOf(&thread->mStage->mRunning);
        thread->mWaiting = false;
    }
    if (removeAbove) RemoveTasksAbove();
}

void CTask::Attach(CTask* task, CTaskThread* thread, bool owned) {
    if (!task) return;
    task->mOwned = owned;
    task->mThread = thread;
    task->mNext = thread->mTaskTop;
    thread->mTaskTop = task;
}

// ---------------------------------------------------------------------------------------------------------------
// CTaskThread

CTaskThread::CTaskThread(CTaskStage* stage) : mStage(stage) {
    taskThreads.Update(1);
    MoveToTailOf(&stage->mRunning);
}

CTaskThread::CTaskThread(Blank) : mStage(nullptr) { taskThreads.Update(1); }

CTaskThread::~CTaskThread() {
    while (mTaskTop) {
        CTask* top = mTaskTop;
        mTaskTop = top->mNext;
        top->mNext = nullptr;
        top->mThread = nullptr;
        if (top->mOwned) delete top;
    }
    taskThreads.Update(-1);
    WEAK_InvalidateAll(mWeakHead);
    Unlink();
}

void CTaskThread::RemoveAllTasks() {
    while (mTaskTop) {
        CTask* top = mTaskTop;
        mTaskTop = top->mNext;
        top->mNext = nullptr;
        top->mThread = nullptr;
        if (top->mOwned) delete top;
    }
    mPending = 0;
    if (mWaiting) {
        MoveToTailOf(&mStage->mRunning);
        mWaiting = false;
    }
}

int CTaskThread::Execute() {
    if (--mPending > 0) return 0;
    while (CTask* task = mTaskTop) {
        bool destroyed = false;
        task->mDestroyed = &destroyed;
        int result;
        try {
            result = task->Execute();
        } catch (...) {
            // A callback may throw before or after destroying the current
            // task. Never leave a pointer into the unwound stack on a survivor.
            if (!destroyed) task->mDestroyed = nullptr;
            throw;
        }
        if (!destroyed) task->mDestroyed = nullptr;
        switch (result) {
        case kTaskAbortTick:
            return -2;
        case kTaskKillThread:
            RemoveAllTasks();
            return -1;
        case kTaskWait:
            StartWaiting();
            return 0;
        case kTaskDone:
            // As in the original, the task is touched here even when its Execute destroyed it.
            if (task->mOwned) delete task;
            else RemoveTask(task);
            break;
        case kTaskAgain:
            mPending = 0;
            if (mWaiting) return 0;
            break;
        case 1:
            mPending = 1;
            return 0;
        default:
            mPending = result - 1;
            return 0;
        }
    }
    return -1;
}

bool CTaskThread::PopTask() {
    CTask* top = mTaskTop;
    if (!top) return false;
    mTaskTop = top->mNext;
    top->mNext = nullptr;
    top->mThread = nullptr;
    if (top->mOwned) delete top;
    return true;
}

void CTaskThread::RemoveTask(CTask* task) {
    CTask** p = &mTaskTop;
    while (*p != task) p = &(*p)->mNext;
    *p = task->mNext;
    task->mNext = nullptr;
    task->mThread = nullptr;
}

void CTaskThread::StartWaiting() {
    if (mWaiting) return;
    MoveToTailOf(&mStage->mWaiting);
    mWaiting = true;
}

void CTaskThread::StopWaiting() {
    MoveToTailOf(&mStage->mRunning);
    mWaiting = false;
}

// ---------------------------------------------------------------------------------------------------------------
// Events

STaskEventLinkage::~STaskEventLinkage() {
    mThread.UnlinkFromChain();
    WEAK_InvalidateAll(mWeakHead);
    Unlink();
}

CTaskEvent::~CTaskEvent() {
    while (!mLinkages.Empty()) {
        STaskEventLinkage* link = static_cast<STaskEventLinkage*>(mLinkages.mNext);
        CTaskThread* thread = link->mThread.Get();
        delete link;
        if (thread) thread->RemoveAllTasks();
    }
    mLinkages.Unlink();
}

void CTaskEvent::Set(bool set) {
    if (set) {
        while (!mLinkages.Empty()) {
            STaskEventLinkage* link = static_cast<STaskEventLinkage*>(mLinkages.mNext);
            CTaskThread* thread = link->mThread.Get();
            delete link;
            if (thread) {
                thread->mPending = 0;
                if (thread->mWaiting) {
                    thread->MoveToTailOf(&thread->mStage->mRunning);
                    thread->mWaiting = false;
                }
            }
        }
    }
    mSet = set;
}

STaskEventLinkage* CTaskEvent::Wait(CTaskThread* thread) {
    if (mSet) return nullptr;
    if (!thread->mWaiting) {
        thread->MoveToTailOf(&thread->mStage->mWaiting);
        thread->mWaiting = true;
    }
    STaskEventLinkage* link = new STaskEventLinkage;
    link->mThread.Set(thread);
    link->MoveToTailOf(&mLinkages);
    return link;
}

} // namespace Moho

namespace Moho {

// ---------------------------------------------------------------------------------------------------------------
// CTaskStage

CTaskStage::~CTaskStage() {
    DestroyThreads();
    mWaiting.Unlink();
    mRunning.Unlink();
}

void CTaskStage::DestroyThreads() {
    mUnk10 = false;
    while (mRunning.mNext != &mRunning) delete static_cast<CTaskThread*>(mRunning.mNext);
    while (mWaiting.mNext != &mWaiting) delete static_cast<CTaskThread*>(mWaiting.mNext);
}

CTaskThread* CTaskStage::NewThread(CTask* task, bool owned) {
    if (!task) return nullptr;
    CTaskThread* thread = new CTaskThread(this);
    task->mOwned = owned;
    task->mThread = thread;
    task->mNext = thread->mTaskTop;
    thread->mTaskTop = task;
    return thread;
}

void CTaskStage::Tick() {
    DListNode done;
    // A callback can fail with one or more live threads on this local
    // list. Always return them to the stage before its sentinel disappears.
    const auto returnThreads = [&]() noexcept {
        if (!done.Empty()) {
            DListNode* first = done.mNext;
            DListNode* last = done.mPrev;
            DListNode* oldTail = mRunning.mPrev;
            oldTail->mNext = first;
            mRunning.mPrev = last;
            last->mNext = &mRunning;
            first->mPrev = oldTail;
            done.mPrev = &done;
            done.mNext = &done;
        }
    };
    try {
        while (mRunning.mNext != &mRunning) {
            CTaskThread* thread = static_cast<CTaskThread*>(mRunning.mNext);
            thread->MoveToTailOf(&done);
            int result = thread->Execute();
            if (result == -2) thread->MoveToTailOf(&mRunning);
            else if (result == -1) delete thread;
        }
    } catch (...) {
        returnThreads();
        throw;
    }
    returnThreads();
}

} // namespace Moho
