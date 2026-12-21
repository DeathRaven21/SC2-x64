#include "../src/moho/MessageWait.h"
#include "../src/moho/ThreadDispatch.h"
#include "msgwait_fixture.h"
#include <chrono>
#include <optional>
#include <thread>

static std::optional<Moho::MessageWaitSet> objects;
static std::mutex gate;
static std::condition_variable wake;
static std::thread modifier;
static void Modify();

static BOOL WINAPI Signal(HANDLE handle) {
    Check(handle == Token(0x100));
    std::lock_guard lock(gate);
    ++signals;
    wake.notify_one();
    return TRUE;
}
static void Interleave() {
    std::unique_lock lock(gate);
    modifier = std::thread(Modify);
    Check(wake.wait_for(lock, std::chrono::seconds(5), [] { return signals != 0; }));
}
static void Finish() { if (modifier.joinable()) modifier.join(); }
static void Begin() { objects.emplace(Moho::MessageWaitCalls{Create, Close, Signal, FakeMessageWait}); }
static void End() { objects.reset(); }
static void Add(HANDLE handle) { objects->Add(handle); }
static void Remove(HANDLE handle) { objects->Remove(handle); }
static void Wait(DWORD ms) { objects->Wait(ms); }
static void SetAffinity(bool first) { Moho::PinCurrentThread(first, {Affinity, Pin}); }
#include "msgwait_script.inc"

int main(int argc, char** argv) {
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 768);
    available = (DWORD_PTR{1} << 63) | (DWORD_PTR{1} << 35);
    selected = 0;
    SetAffinity(false);
    Check(selected == DWORD_PTR{1} << 63);
    selected = 0;
    SetAffinity(true);
    Check(selected == DWORD_PTR{1} << 35);
    selected = 0;
    querying = false;
    SetAffinity(true);
    Check(!selected);

    // Also verify that the actual alertable wait delivers work to the engine
    // thread and that an external event remains owned by its creator.
    Moho::ThreadDispatcher dispatcher;
    dispatcher.RegisterCurrentThread();
    bool delivered = false;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    Check(event);
    {
        Moho::MessageWaitSet real;
        real.Add(event);
        Check(dispatcher.Post([&] { delivered = true; }));
        real.Wait(10);
        Check(delivered);
        real.Remove(event);
        real.Add(event);
    }
    Check(SetEvent(event) && WaitForSingleObject(event, 0) == WAIT_OBJECT_0);
    CloseHandle(event);
    return result;
}
