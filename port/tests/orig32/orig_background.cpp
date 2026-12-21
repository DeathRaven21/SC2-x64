#include "orig32.h"
#include "../background_fixture.h"
#include <cstddef>
#include <cstring>

using U = uint32_t;
struct alignas(8) TaskState {
    U mutex[2], name[7], reserved24, manager, reserved2c, storage[6];
    int status;
    float progress;
    bool pause, abort;
    U condition[9];
    bool detached;
};
static_assert(sizeof(TaskState) == 128 && offsetof(TaskState, status) == 0x48 &&
              offsetof(TaskState, detached) == 0x78);
struct Control { TaskState* state; };
struct Worker { U proc; TaskState* state; U reserved; };
static struct { TaskState* state; Worker* thread; } owner;
static U profile[4];
static int live;
static bool clearDuringWait, abortDuringWait, threw;

static bool Work(Control&);
static void __cdecl Manage(U* from, U* to, int op) {
    Check(from[0] == 0x5a7696ee);
    if (!op) {
        std::memcpy(to, from, 24);
        ++live;
    } else {
        Check(op == 2);
        --live;
    }
}
static bool __cdecl Invoke(U* self, Control* control) {
    Check(self[0] == 0x5a7696ee && live == 1);
    return Work(*control);
}
static void Begin(const char* name) {
    static U table[]{P(reinterpret_cast<void*>(Manage)), P(reinterpret_cast<void*>(Invoke))};
    owner.state = static_cast<TaskState*>(std::calloc(1, sizeof(TaskState)));
    live = 1;
    profile[3] = workerColor = 0;
    Call(0x414a70, {}, {P(owner.state), P(name), P(table), 0, 0x5a7696ee, 0, 0, 0, 0, 0});
    Check(live == 1);
}
static U __cdecl Profile() { return P(profile); }
static U Color() { return profile[3]; }
static void __fastcall ThreadName(const char* name) { Named(name); }
static void __cdecl Logging(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    Log(fmt, ap);
    va_end(ap);
}

// Run the mapped worker on the loader thread at join. The actual scheduling,
// worker callback, owner destruction and state transitions stay in game code.
static Worker* __stdcall Launch(Worker* worker, U proc, TaskState* state) {
    Check(proc == 0x415240 && state == owner.state);
    *worker = {proc, state, 0};
    return worker;
}
static void __thiscall Join(Worker* worker) { Call(worker->proc, {}, {P(worker->state)}); }
static void __thiscall Destroy(Worker*) {}
static void Start() { Call(0x414f20, {0, 0, 0, 0, P(&owner)}); }
static void Pause() { Call(0x415060, {0, 0, 0, 0, P(&owner)}); }
static void Abort() { Call(0x415110, {0, 0, 0, 0, P(&owner)}); }
static void StartAndWait() { Call(0x415200, {P(&owner)}); }
static void Drop() {
    Call(0x414d50, {}, {P(&owner)});
    owner = {};
}
static void DropFromWorker() { Drop(); }
static void Detached() { Start(); Join(owner.thread); }
static bool Released() { return live == 0; }
static int Status() { return owner.state->status; }
static void State(Control& c) {
    auto& s = *c.state;
    std::printf("%d/%d/%d/%d/%d ", s.status, int(s.progress * 2), s.pause, s.abort, s.detached);
}
static void SetProgress(Control& c, float value) { c.state->progress = value; }
static void Checkpoint(Control& c) { Call(0x414b70, {}, {P(&c)}); }
static void WakeDuringCheckpoint(Control& c, bool clearOnly) {
    clearDuringWait = clearOnly;
    Checkpoint(c);
}
static bool __fastcall Wait(void* condition, U* lock, U, U, U, U, U, U, U, U) {
    Check(condition == owner.state->condition && *lock == P(owner.state) && Status() == 1);
    Call(0x40f090, {0, P(lock)});
    *reinterpret_cast<bool*>(lock + 1) = false;
    if (abortDuringWait) Abort();
    else if (clearDuringWait) owner.state->pause = false;
    else Start();
    Call(0x40ee70, {0, P(lock)});
    return true;
}

// Mapped MSVC EH cannot unwind the host frames. Check the actual exception
// and throw-info, then restore ESI for the checkpoint's ordinary unlock tail.
extern "C" __attribute__((used)) void __cdecl CaptureBackgroundThrow(U* ex, U info) {
    Check(info == 0x1443480 && *ex == 0x133af74);
    threw = true;
}
__attribute__((naked)) static void __stdcall ThrowHook(U*, U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureBackgroundThrow\n\t"
                     "addl $8, %esp\n\tmovl 8(%ebp), %esi\n\tret $8");
}
static int CatchStatus() {
    U frame[12]{}, result;
    __asm__ volatile("pushl %%ebp\n\tmovl %1, %%ebp\n\tmovl $0x415335, %%eax\n\t"
                     "call *%%eax\n\tpopl %%ebp" : "=&a"(result) : "r"(frame + 8) : "memory", "cc");
    Check(result == 0x415349 && frame[7] == 0xffffffff);
    return int(frame[1]);
}
static void TestAbort() {
    for (bool pause : {false, true}) {
        threw = false;
        abortDuringWait = pause;
        Begin("abort");
        Start();
        Control c{owner.state};
        SetProgress(c, 9);
        if (pause) Pause();
        else Abort();
        Checkpoint(c);
        owner.state->status = CatchStatus();
        std::printf("caught %d %d\n", threw && c.state->abort && c.state->progress == 0, Status());
        Drop();
        Check(Released());
    }
}
#include "../background_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    *reinterpret_cast<U*>(0x18ca4d0) = P(profile);
    HookJump(0x518ce0, reinterpret_cast<void*>(Profile));
    HookJump(0xb83ba0, reinterpret_cast<void*>(ThreadName));
    HookJump(0xb7d2b0, reinterpret_cast<void*>(Logging));
    HookJump(0x4154f0, reinterpret_cast<void*>(Launch));
    HookJump(0xefd8b0, reinterpret_cast<void*>(Join));
    HookJump(0xefd710, reinterpret_cast<void*>(Destroy));
    HookJump(0x416aa0, reinterpret_cast<void*>(Wait));
    HookJump(0xf0dc2a, reinterpret_cast<void*>(ThrowHook));
    return Run(argc > 1 ? std::atoi(argv[1]) : 384);
}
