#include "gpg/TimedMutex.h"
#include "timedmutex_fixture.h"
#include <system_error>
#include <thread>

static U reads;
struct ScriptEvent {
    U id = Create();
    ~ScriptEvent() { Close(id); }
    bool Wait(U ms) { return ::Wait(id, ms); }
    void Signal() { ::Signal(id); }
    static Tick Now() { ++reads; return s.now; }
};
using Mutex = gpg::detail::BasicTimedMutex<ScriptEvent>;
static Mutex* active;

static void Prepare() {
    // Use real auto-reset events as well as the scripted interleavings.
    gpg::TimedMutex mutex;
    std::unique_lock owner(mutex);
    try { owner.lock(); Check(false); }
    catch (const std::system_error&) {}
    Check(!mutex.TryLockUntil(gpg::calendar::UtcNow()));
    Check(!mutex.TryLockUntil(gpg::calendar::UtcNow() + 1000));
    unsigned count = 0;
    std::thread workers[4];
    for (auto& worker : workers) worker = std::thread([&] {
        for (unsigned i = 0; i < 2500; ++i) {
            std::lock_guard lock(mutex);
            ++count;
        }
    });
    owner.unlock();
    for (auto& worker : workers) worker.join();
    Check(count == 10000);
}
static void SetTime(Tick now) { s.now = now; }
static U Reads() { return reads; }
static void ResetClock() { reads = 0; }
static bool Timed(Tick deadline) { return active->TryLockUntil(deadline); }
static void Acquire() { active->lock(); }
static void Release() { active->unlock(); }

struct Guard {
    std::unique_lock<Mutex> owner;
    explicit Guard(bool acquire) : owner(*active, std::defer_lock) {
        if (acquire) owner.lock();
        Check(owner.owns_lock() == acquire);
    }
    void Lock() { owner.lock(); Check(owner.owns_lock()); }
};
#include "timedmutex_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 4096); }
