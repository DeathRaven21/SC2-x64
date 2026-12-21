#include "../moho/ThreadDispatch.h"
#include <windows.h>
#include <utility>

namespace Moho {

ThreadDispatcher& MainThreadDispatcher() {
    static ThreadDispatcher dispatcher;
    return dispatcher;
}

void ThreadDispatcher::RegisterCurrentThread() {
    // Keep a handle to the registering thread. A recycled numeric ID can
    // never redirect a callback to another thread or another process.
    HANDLE target = nullptr;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                    &target, THREAD_SET_CONTEXT | SYNCHRONIZE, FALSE, 0);
    std::shared_ptr<void> local;
    if (target) local.reset(target, CloseHandle);
    std::lock_guard lock(mMutex);
    mId = GetCurrentThreadId();
    mTarget = std::move(local);
}

bool ThreadDispatcher::IsCurrentThread() const {
    return GetCurrentThreadId() == ThreadId();
}

std::uint32_t ThreadDispatcher::ThreadId() const {
    std::lock_guard lock(mMutex);
    return mId;
}

static void CALLBACK Deliver(ULONG_PTR argument) { // 0x417a70
    using Work = std::function<void()>;
    std::unique_ptr<Work> work(reinterpret_cast<Work*>(argument));
    (*work)();
}

bool ThreadDispatcher::Post(std::function<void()> work, std::uint32_t id) const {
    std::shared_ptr<void> target;
    {
        std::lock_guard lock(mMutex);
        if (id && id != mId) return false;
        target = mTarget;
    }
    if (!target || WaitForSingleObject(target.get(), 0) != WAIT_TIMEOUT) return false;

    // The callback may have run before the queue call returns. Only the
    // failure path owns the allocation once the request has been issued.
    auto* copy = new std::function<void()>(work);
    if (QueueUserAPC(Deliver, target.get(), reinterpret_cast<ULONG_PTR>(copy))) return true;
    delete copy;
    return false;
}

} // namespace Moho
