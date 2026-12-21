#include "../src/moho/ReadWriteLock.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <shared_mutex>
#include <thread>

struct Counts { unsigned readers, waiting; bool writer; };
static std::optional<Moho::ReadWriteLock> mutex;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Begin() { mutex.emplace(); }
static void End() { mutex.reset(); }
static Counts Snapshot() {
    std::lock_guard lock(mutex->mMutex);
    return {mutex->mReaders, mutex->mWaitingWriters, mutex->mWriter};
}
static void Read() { mutex->lock_shared(); }
static void Write() { mutex->lock(); }
static void ReleaseReader() { mutex->unlock_shared(); }
static void ReleaseWriter() { mutex->unlock(); }
static void ReleaseOwners();

template<class Predicate> static void Until(Predicate ready) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!ready()) {
        Check(std::chrono::steady_clock::now() < end);
        std::this_thread::yield();
    }
}

static void AcquireBlocked(bool writer) {
    std::atomic<bool> entering{false};
    std::thread releasing([&] {
        Until([&] { return writer ? Snapshot().waiting == 1 : entering.load(); });
        ReleaseOwners();
    });
    entering = true;
    if (writer) Write();
    else Read();
    releasing.join();
}
#include "rwlock_script.inc"

static void VerifyPriority() {
    Begin();
    std::shared_lock existing(*mutex);
    std::atomic<unsigned> order{0};
    std::atomic<bool> entering{false};
    std::thread writer([&] {
        std::unique_lock guard(*mutex);
        Check(++order == 1);
    });
    Until([] { return Snapshot().waiting == 1; });
    std::thread reader([&] {
        entering = true;
        std::shared_lock guard(*mutex);
        Check(++order == 2);
    });
    Until([&] { return entering.load(); });
    existing.unlock();
    writer.join();
    reader.join();
    Check(order == 2);
    End();
}
int main(int argc, char** argv) {
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 512);
    VerifyPriority();
    return result;
}
