#include "async_network.h"
#include "session_storage.h"

namespace asyncnetwork {
using namespace asyncnetwork32;
struct Original {
    U slots[6]{},storage[9]{};
    U self=P(storage);
    static inline U polls=0,result=0;
    static void __thiscall Execute(U object) {
        std::printf(" execute");
        if (!polls) Word(object+0x20)=result;
    }
    static void __thiscall Poll(U object) {
        Call(0xae49e0,{0,object});
        std::printf(" poll");
        Check(polls);
        if (!--polls) Word(object+0x20)=result;
    }
    static void __thiscall Cancelled(U object) {
        Call(0xae49f0,{0,object});
        std::printf(" cancel%u",Word(object+0x20));
    }
    static void __thiscall Completed(U object) {
        Call(0xae4a00,{0,object});
        std::printf(" complete%u",Word(object+0x20));
    }
    Original() {
        Call(0xae4970,{self});
        Check(Word(self)==0x13a1af0 && Word(self+0x1c)==10);
        slots[0]=P(reinterpret_cast<void*>(Execute));
        slots[1]=P(reinterpret_cast<void*>(Poll));
        slots[2]=P(reinterpret_cast<void*>(Cancelled));
        slots[3]=P(reinterpret_cast<void*>(Completed));
        slots[4]=0xae4a10;
        Word(self)=P(slots);
    }
    ~Original() {
        Call(0xae49a0,{0,self});
        Check(!liveEvents);
    }
    void Begin(Trial t) {
        polls=t.Polls();
        result=t.Result();
        Word(self+0x1c)=t.Interval();
        Call(0xae4600,{0,0,0,0,self});
    }
    void Wait() {
        schedule.waitPump=true;
        Call(0xae46c0,{0,0,0,0,self});
        schedule.waitPump=false;
    }
    void Pump() { asyncnetwork32::Pump(); }
    void Stop() { Call(0xae47b0,{0,0,0,0,self}); }
    void Show() { std::printf(" state%u.%u",Word(self+0x20),unsigned(B(self+8))); }
};
} // namespace asyncnetwork
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Calls(0xae4ba6,0x415cb0);
    storage32::Release(0xae4b80,0xae4bf0,0xae4bf4,0x415dc0);
    asyncnetwork32::Prepare();
    return asyncnetwork::Run<asyncnetwork::Original>(argc,argv);
}
