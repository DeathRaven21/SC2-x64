#include "orig32.h"
#include "../msgwait_fixture.h"
#include <cstring>

using U = uint32_t;
static U objects;
static void* mainFiber;
static void* changeFiber;
static void Modify();

static BOOL WINAPI Signal(HANDLE handle) {
    Check(handle == Token(0x100));
    ++signals;
    return TRUE;
}

// Alternate the actual list modifier and message-wait stacks on one loader
// thread. Only the OS wait and the Boost condition sleep are simulated. Both
// routines update their own counters and lock the original mutex.
static void WINAPI Modifier(void*) {
    for (;;) {
        Modify();
        SwitchToFiber(mainFiber);
    }
}
static void Interleave() { SwitchToFiber(changeFiber); }
static void Finish() {
    auto* state = reinterpret_cast<U*>(objects);
    Check(!state[6] && !state[16]);
}
static bool __fastcall SleepOn(U condition, U* lock, U, U, U, U, U, U, U, U) {
    Check(*lock == objects && (condition == objects + 0x1c || condition == objects + 0x44));
    Call(0x40f090, {0, P(lock)});
    *reinterpret_cast<bool*>(lock + 1) = false;
    SwitchToFiber(condition == objects + 0x1c ? mainFiber : changeFiber);
    Call(0x40ee70, {0, P(lock)});
    return true;
}

static int __cdecl Move(void* to, U availableBytes, const void* from, U bytes) {
    Check(bytes <= availableBytes);
    std::memmove(to, from, bytes);
    return 0;
}
static void Begin() { objects = Call(0x418530); Check(objects == 0x1936f60); }
static void End() { Call(0x418650); }
static void Add(HANDLE handle) { Call(0x418730, {}, {objects, P(handle)}); }
static void Remove(HANDLE handle) { Call(0x4188a0, {0, objects}, {P(handle)}); }
static void Wait(DWORD ms) { Call(0x4189c0, {}, {objects, ms}); }
static void SetAffinity(bool first) { Call(0x4184a0, {}, {first}); }
#include "../msgwait_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    SetImport(0x10c559c, reinterpret_cast<void*>(GetCurrentProcess));
    SetImport(0x10c5574, reinterpret_cast<void*>(GetCurrentThread));
    SetImport(0x10c557c, reinterpret_cast<void*>(Affinity));
    SetImport(0x10c5578, reinterpret_cast<void*>(Pin));
    SetImport(0x10c5570, reinterpret_cast<void*>(Create));
    SetImport(0x10c55bc, reinterpret_cast<void*>(Close));
    SetImport(0x10c55b4, reinterpret_cast<void*>(Signal));
    SetImport(0x10c58ec, reinterpret_cast<void*>(FakeMessageWait));
    HookJump(0xefde0a, reinterpret_cast<void*>(Move));
    HookJump(0x416aa0, reinterpret_cast<void*>(SleepOn));
    mainFiber = ConvertThreadToFiber(nullptr);
    changeFiber = CreateFiber(0, Modifier, nullptr);
    Check(mainFiber && changeFiber);
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 768);
    DeleteFiber(changeFiber);
    Check(ConvertFiberToThread());
    return result;
}
