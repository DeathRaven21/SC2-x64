#include "calendar.h"
#include "../timedmutex_fixture.h"

static U __stdcall NewEvent(U attrs, U manual, U initial, U name) {
    Check(!(attrs | manual | initial | name));
    return Create();
}
static U __stdcall CloseEvent(U event) { Close(event); return 1; }
static U __stdcall Set(U event) { Signal(event); return 1; }
static U __stdcall WaitForOne(U event, U ms) {
    return Wait(event, ms) ? 0 : s.failed ? 0xffffffffu : 258u;
}

struct Mutex {
    U state, event;
    Mutex() : state(~0u), event(~0u) {
        Call(0x40fd20, {0, P(this)});
        Check(!state && !event);
    }
    ~Mutex() {
        Check(!state);
        Call(0x40fd50, {0, P(this)});
        Check(!event);
    }
};
static Mutex* active;
static void Prepare() {
    calendar32::Prepare();
    SetImport(0x10c55ac, reinterpret_cast<void*>(&WaitForOne));
    SetImport(0x10c55b4, reinterpret_cast<void*>(&Set));
    SetImport(0x10c55b8, reinterpret_cast<void*>(&NewEvent));
    SetImport(0x10c55bc, reinterpret_cast<void*>(&CloseEvent));
    Tick ticks{};
    Check(Call(0x40c6c0, {0, P(&ticks)}, {0x01234567, 0xfedcba98}) == P(&ticks));
    Check(std::uint64_t(ticks) == 0xfedcba9801234567ULL);
}
static void SetTime(Tick now) {
    s.now = now;
    calendar32::fileTime = 116444736000000000ULL + std::uint64_t(now - Epoch) * 10;
}
static U Reads() { return calendar32::reads; }
static void ResetClock() { calendar32::reads = 0; }
static bool Timed(Tick deadline) {
    return (Call(0x40c5e0, {0, P(active)}, {P(&deadline)}) & 255) != 0;
}
static void Acquire() { Call(0x40ee20, {0, P(active)}); }
static void Release() { Call(0x40f050, {0, P(active)}); }

struct Guard {
    U object, owns;
    explicit Guard(bool acquire) : object(P(active)), owns(0) {
        if (acquire) Call(0x40eeb0, {0, P(this)}, {P(active)});
        Check(object == P(active) && (Call(0x40eed0, {0, P(this)}) & 255) == U(acquire));
    }
    void Lock() { Call(0x40ee70, {0, P(this)}); Check(owns == 1); }
    ~Guard() { Call(0x40f090, {0, P(this)}); }
};
#include "../timedmutex_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 4096);
}
