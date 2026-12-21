#include "orig32.h"
#include <cstdio>
#include <cstdlib>

using U = uint32_t;
struct Counts { unsigned readers, waiting; bool writer; };
static U mutex;
static bool waiting;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Begin() {
    mutex = Call(0x417ff0);
    Check(mutex == 0x1936fc8);
}
static void End() { Call(0x418060); }
static Counts Snapshot() {
    U* data = reinterpret_cast<U*>(mutex);
    return {data[11], data[12], (data[13] & 0xff) != 0};
}
static void Read() { Call(0x418100, {}, {mutex}); }
static void Write() { Call(0x4182c0, {}, {mutex}); }
static void ReleaseReader() { Call(0x418210, {0, mutex}); }
static void ReleaseWriter() { Call(0x4183e0, {0, mutex}); }
static void ReleaseOwners();
static bool __fastcall Wait(U condition, U* lock, U, U, U, U, U, U, U, U) {
    Check(waiting && condition == mutex + 8 && *lock == mutex);
    waiting = false;
    Call(0x40f090, {0, P(lock)});
    *reinterpret_cast<bool*>(lock + 1) = false;
    ReleaseOwners();
    Call(0x40ee70, {0, P(lock)});
    return true;
}
static void AcquireBlocked(bool writer) {
    waiting = true;
    if (writer) Write();
    else Read();
    Check(!waiting);
}
#include "../rwlock_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0x416aa0, reinterpret_cast<void*>(Wait));
    return Run(argc > 1 ? std::atoi(argv[1]) : 512);
}
