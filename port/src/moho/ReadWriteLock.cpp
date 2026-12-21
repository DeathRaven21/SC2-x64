#include "ReadWriteLock.h"

namespace Moho {

ReadWriteLock::~ReadWriteLock() {
    std::lock_guard lock(mMutex);
}

void ReadWriteLock::lock_shared() {
    std::unique_lock lock(mMutex);
    while (mWriter || mWaitingWriters) mWake.wait(lock);
    ++mReaders;
}

void ReadWriteLock::unlock_shared() {
    std::lock_guard lock(mMutex);
    --mReaders;
    if (!mReaders && mWaitingWriters) mWake.notify_all();
}

void ReadWriteLock::lock() {
    std::unique_lock lock(mMutex);
    if (mReaders || mWriter) {
        ++mWaitingWriters;
        do mWake.wait(lock); while (mReaders || mWriter);
        --mWaitingWriters;
    }
    mWriter = true;
}

void ReadWriteLock::unlock() {
    std::lock_guard lock(mMutex);
    mWriter = false;
    mWake.notify_all();
}

} // namespace Moho
