#include "../src/moho/BackgroundTask.h"
#include "background_fixture.h"
#include <chrono>

using Control = Moho::CBackgroundTaskControl;
using Task = Moho::CBackgroundTask;
using StatusCode = Moho::BackgroundStatus;

namespace gpg {
void LOG_Printf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    Log(fmt, ap);
    va_end(ap);
}
void NameCurrentThread(const char* name) { Named(name); }
} // namespace gpg

static bool Work(Control&);
static std::unique_ptr<Task> owner;
static std::mutex gate;
static std::condition_variable event;
static bool startReturned, released;

static void SetColor(uint32_t color) { workerColor = color; }
static uint32_t Color() { return workerColor; }
static void State(Control& control) {
    auto& s = *control.mState;
    std::lock_guard lock(s.mMutex);
    std::printf("%d/%d/%d/%d/%d ", int(s.mStatus), int(s.mProgress * 2), s.mPause, s.mAbort, s.mDetached);
}
static void SetProgress(Control& control, float amount) {
    std::lock_guard lock(control.mState->mMutex);
    control.mState->mProgress = amount;
}
static void Checkpoint(Control& control) { control.Checkpoint(); }
static void Begin(const char* name) {
    startReturned = released = false;
    workerColor = 0;
    auto token = std::shared_ptr<void>(nullptr, [](void*) {
        std::lock_guard lock(gate);
        released = true;
        event.notify_all();
    });
    owner = std::make_unique<Task>(name, [token](Control& control) { return Work(control); }, SetColor);
}
static void Start() { owner->Start(); }
static void StartAndWait() { owner->StartAndWait(); }
static void Pause() { owner->Pause(); }
static void Abort() { owner->Abort(); }
static int Status() { return int(owner->Status()); }
static void Drop() { owner.reset(); }
static bool Released() {
    std::lock_guard lock(gate);
    return released;
}
static void WakeDuringCheckpoint(Control& control, bool clearOnly) {
    std::thread waker([&] {
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (owner->Status() != StatusCode::Paused) {
            Check(std::chrono::steady_clock::now() < limit);
            std::this_thread::yield();
        }
        if (!clearOnly) Start();
        else {
            std::lock_guard lock(control.mState->mMutex);
            control.mState->mPause = false;
            control.mState->mWake.notify_all();
        }
    });
    Checkpoint(control);
    waker.join();
}
static void DropFromWorker() {
    std::unique_lock lock(gate);
    Check(event.wait_for(lock, std::chrono::seconds(5), [] { return startReturned; }));
    lock.unlock();
    Drop();
}
static void Detached() {
    Start();
    std::unique_lock lock(gate);
    startReturned = true;
    event.notify_all();
    Check(event.wait_for(lock, std::chrono::seconds(5), [] { return released; }));
}

// Exercise the real throw, lock unwinding and catch with a running worker
// and again while blocked on its condition variable.
static void TestAbort() {
    for (bool pause : {false, true}) {
        bool caught = false;
        owner = std::make_unique<Task>("abort", [&](Control& c) {
            SetProgress(c, 9);
            if (!pause) Abort();
            else Pause();
            try { c.Checkpoint(); }
            catch (const Moho::XBackgroundTaskAborted&) {
                std::lock_guard lock(c.mState->mMutex);
                caught = c.mState->mProgress == 0 && c.mState->mAbort;
                throw;
            }
            return false;
        });
        Start();
        if (pause) {
            const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
            while (owner->Status() != StatusCode::Paused) {
                Check(std::chrono::steady_clock::now() < limit);
                std::this_thread::yield();
            }
            Abort();
        }
        StartAndWait();
        std::printf("caught %d %d\n", caught, Status());
        Drop();
    }
}
#include "background_script.inc"

int main(int argc, char** argv) {
    return Run(argc > 1 ? std::atoi(argv[1]) : 384);
}
