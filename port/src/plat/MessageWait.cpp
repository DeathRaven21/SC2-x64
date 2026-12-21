#include "../moho/MessageWait.h"
#include <algorithm>
#include <climits>

namespace Moho {

void PinCurrentThread(bool lowest, AffinityCalls calls) {
    DWORD_PTR process = 0, system = 0;
    if (!calls.query(GetCurrentProcess(), &process, &system)) return;
    constexpr unsigned bits = sizeof(DWORD_PTR) * CHAR_BIT;
    for (unsigned i = 0; i < bits; ++i) {
        const DWORD_PTR mask = DWORD_PTR{1} << (lowest ? i : bits - 1 - i);
        if (process & mask) {
            calls.set(GetCurrentThread(), mask);
            return;
        }
    }
}

MessageWaitSet::MessageWaitSet(MessageWaitCalls calls) : mHandles(1), mCalls(calls) {
    mHandles.front() = mCalls.create(nullptr, FALSE, FALSE, nullptr);
}

MessageWaitSet::~MessageWaitSet() {
    std::lock_guard lock(mMutex);
    if (mHandles.front()) mCalls.close(mHandles.front());
}

void MessageWaitSet::Add(HANDLE handle) { Change(handle, true); }
void MessageWaitSet::Remove(HANDLE handle) { Change(handle, false); }

void MessageWaitSet::Change(HANDLE handle, bool add) {
    std::unique_lock lock(mMutex);

    // The count must also drop if appending to the vector throws (0x418520).
    struct ChangeGuard {
        MessageWaitSet& set;
        explicit ChangeGuard(MessageWaitSet& s) : set(s) { ++set.mChanging; }
        ~ChangeGuard() {
            if (!--set.mChanging) set.mChangesEnded.notify_all();
        }
    } guard(*this);

    while (mWaiting) {
        mCalls.signal(mHandles.front());
        mWaitEnded.wait(lock);
    }
    if (add) {
        mHandles.push_back(handle);
    } else {
        auto found = std::find(mHandles.begin() + 1, mHandles.end(), handle);
        if (found != mHandles.end()) mHandles.erase(found);
    }
}

void MessageWaitSet::Wait(DWORD milliseconds) {
    std::unique_lock lock(mMutex);
    for (;;) {
        while (mChanging) mChangesEnded.wait(lock);
        ++mWaiting;
        lock.unlock();

        // Match the original input bits even on SDKs with a newer QS_ALLINPUT.
        const DWORD result = mCalls.wait(static_cast<DWORD>(mHandles.size()), mHandles.data(),
                                         milliseconds, 0x4ff, MWMO_ALERTABLE | MWMO_INPUTAVAILABLE);

        lock.lock();
        --mWaiting;
        if (!mWaiting && mChanging) mWaitEnded.notify_all();
        // The internal wake requests a list change. Retry with the entire
        // original timeout. Every other result returns to the main loop.
        if (result != WAIT_OBJECT_0) return;
    }
}

} // namespace Moho
