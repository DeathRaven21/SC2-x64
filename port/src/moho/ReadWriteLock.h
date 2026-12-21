#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>

namespace Moho {

// A queued writer blocks new readers, including while other readers still
// hold the lock. The member names allow std::shared_lock and std::unique_lock.
struct ReadWriteLock {
    ReadWriteLock() = default; // 0x417ff0, embedded at 0x1936fc8
    ~ReadWriteLock();          // 0x418060
    void lock_shared();        // 0x418100
    void unlock_shared();      // 0x418210
    void lock();               // 0x4182c0
    void unlock();             // 0x4183e0

    std::mutex mMutex;
    std::condition_variable mWake;
    std::uint32_t mReaders = 0;        // x86 +0x2c
    std::uint32_t mWaitingWriters = 0; // +0x30
    bool mWriter = false;              // +0x34
};

} // namespace Moho
