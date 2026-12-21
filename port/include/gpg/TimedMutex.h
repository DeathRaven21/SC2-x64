// Mutex used by Stats<T>. Its timeout is an absolute UTC time in the
// engine's microsecond calendar. It does not support recursive ownership.
#pragma once
#include "gpg/Calendar.h"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>

namespace gpg {
namespace detail {

// A signal persists until one waiter consumes it, including when the
// unlock races ahead of the first wait. Multiple pending signals coalesce.
class AutoResetEvent {
public:
    bool Wait(std::uint32_t milliseconds);
    void Signal();
    static calendar::Ticks Now() { return calendar::UtcNow(); }
private:
    std::mutex mMutex;
    std::condition_variable mCondition;
    bool mSignaled = false;
};

template<class Event> class BasicTimedMutex {
    static constexpr std::uint32_t Locked = 0x80000000u;
    static constexpr std::uint32_t Pending = 0x40000000u;
    static constexpr std::uint32_t Waiters = 0x3fffffffu;
    std::atomic<std::uint32_t> mState{0};
    std::atomic<Event*> mEvent{nullptr};

    Event* GetEvent() {                                      // 0x40eff0
        auto* event = mEvent.load();
        if (!event) {
            auto* fresh = new Event;
            if (mEvent.compare_exchange_strong(event, fresh)) return fresh;
            delete fresh;
        }
        return event;
    }
public:
    BasicTimedMutex() = default;                             // 0x40fd20
    ~BasicTimedMutex() { delete mEvent.exchange(nullptr); }   // 0x40fd50
    BasicTimedMutex(const BasicTimedMutex&) = delete;
    BasicTimedMutex& operator=(const BasicTimedMutex&) = delete;

    bool TryLockUntil(calendar::Ticks deadline) {             // 0x40c5e0
        if (!(mState.fetch_or(Locked) & Locked)) return true;
        auto old = mState.load();
        while (!mState.compare_exchange_weak(old, old & Locked ? old + 1 : old | Locked)) {}
        if (!(old & Locked)) return true;

        // Counted as a waiter until the claim succeeds or the wait fails.
        try {
            auto* event = GetEvent();
            for (;;) {
                const auto ms = deadline == calendar::PosInfinity ? 0xffffffffu
                    : calendar::MillisecondsUntil(deadline, Event::Now());
                if (!event->Wait(ms)) {
                    mState.fetch_sub(1);
                    return false;
                }

                // An arriving thread may already have acquired the lock.
                // In that case clear Pending and wait for the next unlock.
                old = (old & Waiters) | Pending;
                for (;;) {
                    const auto next = old & Locked ? old : (old - 1) | Locked;
                    if (mState.compare_exchange_weak(old, next & ~Pending)) break;
                }
                if (!(old & Locked)) return true;
            }
        } catch (...) {
            mState.fetch_sub(1);
            throw;
        }
    }

    void lock() { TryLockUntil(calendar::PosInfinity); }     // 0x40ee20
    void unlock() {                                          // 0x40f050, 0x40f090
        const auto old = mState.fetch_add(Locked);
        // The signed CMP against INT_MIN is unequal even for a second
        // release after lock() ignored a failed wait.
        if (old != Locked && !(old & Pending) && !(mState.fetch_or(Pending) & Pending))
            GetEvent()->Signal();
    }
};

} // namespace detail

using TimedMutex = detail::BasicTimedMutex<detail::AutoResetEvent>;

} // namespace gpg
