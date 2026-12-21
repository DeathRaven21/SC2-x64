#include "../src/moho/ThreadDispatch.h"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <thread>

static auto& dispatcher = Moho::MainThreadDispatcher();
static int live;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Register() { dispatcher.RegisterCurrentThread(); }
static bool IsCurrent() { return dispatcher.IsCurrentThread(); }
static unsigned ThreadId() { return dispatcher.ThreadId(); }
static void Delivered(unsigned key);

struct Payload {
    unsigned key;
    explicit Payload(unsigned k) : key(k) { ++live; }
    Payload(const Payload& p) : Payload(p.key) {}
    ~Payload() { --live; }
    void operator()() const { Delivered(key); }
};

static bool Post(unsigned key, unsigned id, bool other) {
    bool queued;
    auto enqueue = [&] {
        if (other) Check(!IsCurrent());
        queued = dispatcher.Post(Payload(key), id);
    };
    if (other) std::thread(enqueue).join();
    else enqueue();
    return queued;
}
static void Drain() {
    while (SleepEx(0, TRUE) == WAIT_IO_COMPLETION) {}
}
#include "threadpost_script.inc"

int main(int argc, char** argv) {
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 512);
    Moho::ThreadDispatcher ended;
    std::thread([&] { ended.RegisterCurrentThread(); }).join();
    Check(!ended.Post([] { std::abort(); }));
    return result;
}
