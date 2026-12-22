#include "async_network.h"
#include "../steammonitor_fixture.h"

namespace steammonitor {
using asyncnetwork32::Word;
using asyncnetwork32::B;
inline Trial* trial=nullptr;
inline U self=0,provider=0,user=0;
inline void __cdecl Step() {
    trial->Step();
    B(provider+0x359)=trial->connected;
}
inline void __cdecl Connected() {
    trial->Change(true);
    B(provider+0x359)=1;
}
inline void __cdecl Disconnected() {
    trial->Change(false);
    B(provider+0x359)=0;
}
inline bool __cdecl Init() { return trial->Init(); }
inline U __cdecl User() { return P(&user); }
inline Id* __thiscall UserId(void*,Id* out) { *out=trial->User();return out; }
inline void __stdcall Sleep(U ms) {
    asyncnetwork32::schedule.Sleep(ms);
    if (trial->tick==trial->Count() && B(self+8)) Call(0xae47b0,{0,0,0,0,self});
}
inline void __thiscall Release(U thread) {
    // During a simulated poll the queue still owns the bound callback.
    if (asyncnetwork32::schedule.inside) std::printf(" release");
    else asyncnetwork32::Destroy(thread);
}
struct Original {
    U storage[9]{},platform[0x35c/4]{},slots[3]{};
    explicit Original(Trial& t) {
        trial=&t;
        provider=Word(0x18f207c)=P(platform);
        B(provider+0x359)=t.connected;
        slots[2]=P(reinterpret_cast<void*>(UserId));
        user=P(slots);
        self=P(storage);
        Call(0xae4970,{self});
        Word(self)=0x13a27d4;
    }
    ~Original() {
        Call(0xafb810,{0,self},{0});
        Check(!asyncnetwork32::liveEvents);
        Word(0x18f207c)=0;
    }
    void Start() { Call(0xae4600,{0,0,0,0,self}); }
    void Pump() {
        // Hold the bound callback until the deterministic stop has returned.
        U entry=asyncnetwork32::holder;
        asyncnetwork32::Pump();
        Call(0x415de0,{},{entry});
        Check(!B(self+8));
    }
};
void Prepare() {
    asyncnetwork32::Prepare();
    HookJump(0xefd710,reinterpret_cast<void*>(Release));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Sleep));
    SetImport(0x10c5b40,reinterpret_cast<void*>(Step));
    SetImport(0x10c5b24,reinterpret_cast<void*>(Init));
    SetImport(0x10c5b30,reinterpret_cast<void*>(User));
    HookJump(0xaff7e0,reinterpret_cast<void*>(Connected));
    HookJump(0xaffa70,reinterpret_cast<void*>(Disconnected));
}
} // namespace steammonitor
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    steammonitor::Prepare();
    return steammonitor::Run<steammonitor::Original>(argc,argv);
}
