#pragma once
#include "gsm_adapter.h"
#include "../asyncnetwork_fixture.h"

// Retain the real bound callback and worker entry. Calls to the platform
// scheduler use deterministic steps on the test thread.
namespace asyncnetwork32 {
using gsmadapter32::Word;
using gsmadapter32::B;
using asyncnetwork::Check;
using asyncnetwork::U;
inline asyncnetwork::Schedule schedule;
inline U holder=0,liveEvents=0;
inline U __stdcall Heap() { return 1; }
inline void* __stdcall Reserve(U,U,U bytes) { return std::calloc(1,bytes); }
inline int __stdcall Dispose(U,U,void* data) { std::free(data);return 1; }
inline U __stdcall MakeEvent(U,U,U,U) { ++liveEvents;return 99; }
inline int __stdcall CloseEvent(U value) { Check(liveEvents && value==99);--liveEvents;return 1; }
inline void __thiscall Start(U thread,U arg) {
    Check(!arg && !Word(thread) && !Word(thread+4));
    holder=Word(thread+8);
    Check(Word(holder)==0x13a1b0c && Word(holder+4)==1 && Word(holder+0x20)==0xae4880);
    schedule.Launched();
}
inline void Pump() {
    schedule.Run([] { Call(Word(Word(holder)+4),{0,holder}); });
}
inline void __thiscall Join(void*) { std::printf(" join");if (schedule.pending) Pump(); }
inline void __thiscall Destroy(U thread) {
    std::printf(" release");
    Call(0x415de0,{},{Word(thread+8)});
}
inline void __stdcall SleepFor(U milliseconds) {
    schedule.Sleep(milliseconds);
    if (schedule.waitPump && !schedule.inside && schedule.pending) Pump();
}
inline void __thiscall Name(const char* text) { std::printf(" name%s",text); }
inline void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    SetImport(0x10c5594,reinterpret_cast<void*>(Heap));
    SetImport(0x10c558c,reinterpret_cast<void*>(Reserve));
    SetImport(0x10c5590,reinterpret_cast<void*>(Dispose));
    SetImport(0x10c55b8,reinterpret_cast<void*>(MakeEvent));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseEvent));
    SetImport(0x10c54b0,reinterpret_cast<void*>(SleepFor));
    HookJump(0xb83ba0,reinterpret_cast<void*>(Name));
    HookJump(0xefcb40,reinterpret_cast<void*>(Start));
    HookJump(0xefd8b0,reinterpret_cast<void*>(Join));
    HookJump(0xefd710,reinterpret_cast<void*>(Destroy));
}
} // namespace asyncnetwork32
