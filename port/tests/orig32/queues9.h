#pragma once
#include "orig32.h"
#include <windows.h>
#include <cstdlib>

// One prepared x86 D3D9 renderer. The lock starts recursively owned by the
// calling thread so tests do not depend on the game's thread/event startup.
namespace queues9 {
using U = uint32_t;
static U dev[0xe4/4]{0x13a71d4};
static U threadId = 1;
static DWORD WINAPI CurrentThread() { return threadId; }
static U& At(U address) { return *reinterpret_cast<U*>(address); }
static void Thread(U id) {
    threadId=id;
    At(0x18f3258)=1;
    At(0x18f325c)=id;
}
static void Init(void* d) {
    SetImport(0x10c5588,(void*)CurrentThread);
    Thread(1);
    At(0x18f3238)=P(dev);
    dev[0x38/4]=1;
    dev[0x9c/4]=P(d);
    At(0x18f3240)=Call(0xba8bf0);
    At(0x18f326c)=Call(0xbace00);
    At(0x18f3244)=At(0x18f3270)=0;
    At(0x18f324c)=At(0x18f3250)=At(0x18f3254)=0;
}
static void Finish() {
    if (At(0x18f3244) || At(0x18f3270) || At(0x18f324c)!=At(0x18f3250)) std::abort();
    Call(0xba8cf0);
    Call(0xbacf00);
    for (auto a:{0x18f3240,0x18f326c,0x18f324c}) std::free(reinterpret_cast<void*>(At(a)));
    At(0x18f3238)=0;
}
}
