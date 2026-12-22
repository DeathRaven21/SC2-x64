#pragma once
#include "gsm_adapter.h"
#include "../lanprovider_fixture.h"
#include <cstdarg>

// Synthetic endpoints and cooperative worker stubs. Every provider operation
// runs on the test thread with no real datagram socket, wait handle or sleep.
namespace lanprovider {
using gsmadapter32::Word;
using gsmadapter32::B;
inline Trial sample{};
inline U self=0,remaining=0,window=0,socketSlots[5]{},socketObject=0;
inline void Inject(U type) {
    gsmplayer::Message packet(type);
    Call(0xaf77f0,{0,self},{P(&packet),P(&socketObject),sample.Address(),sample.Port()});
}
inline void __cdecl Report(const char* format,...) {
    char text[320];
    va_list args;
    va_start(args,format);
    int n=std::vsnprintf(text,sizeof(text),format,args);
    va_end(args);
    Check(n>=0 && n<int(sizeof(text)));
    Log(text);
}
inline int __cdecl Print(char* out,size_t n,const char* format,va_list args) {
    return _vsnprintf(out,n,format,args);
}
// Match the driver-thread fixture. Let the original own the worker closure
// and invoke it through its vtable in Pump, with a synthetic event handle.
inline U __stdcall Heap() { return 1; }
inline void* __stdcall Reserve(U,U,U bytes) { return std::calloc(1,bytes); }
inline int __stdcall Dispose(U,U,void* data) { std::free(data);return 1; }
inline U liveEvents=0;
inline U __stdcall MakeEvent(U,U,U,U) { ++liveEvents;return 99; }
inline int __stdcall CloseEvent(U value) { Check(liveEvents && value==99);--liveEvents;return 1; }
inline void __thiscall Start(U thread,U arg) {
    U data=Word(thread+8);
    Check(!arg && !Word(thread) && !Word(thread+4));
    Check(Word(data)==0x13a2564 && Word(data+4)==1);
    U body=Word(data+0x20);
    Check(Word(data+0x24)==self && (body==0xaf6cf0 || body==0xaf6f10));
    std::printf(" start");
}
inline void __thiscall Join(void*) { std::printf(" join"); }
inline void __thiscall Destroy(U thread) { Call(0x415de0,{},{Word(thread+8)}); }
inline U __cdecl Open(U port,U owner) {
    Check(owner==self);
    std::printf(" open%u",port&65535);
    return sample.Success()?P(&socketObject):0;
}
inline U __thiscall Release(void* p,U flags) {
    Check(flags==1);
    std::printf(" release");
    return P(p);
}
inline void __thiscall Broadcast(void*,gsmplayer::Message* packet,U port) {
    Send(packet->start,packet->Size(),~0u,static_cast<unsigned short>(port));
}
inline void __thiscall Unicast(void*,gsmplayer::Message* packet,U address,U port) {
    Send(packet->start,packet->Size(),address,static_cast<unsigned short>(port));
}
inline void __thiscall Pull(void*) {
    std::printf(" pull");
    if (Word(self+0x50)==2) Inject(0xf5);
}
inline U __thiscall GetEvent(void*) {
    std::printf(" event");
    return P(&socketObject);
}
inline U __cdecl WaitSet() { return P(&window); }
inline void __stdcall Add(void*,U event) { Check(event==P(&socketObject));std::printf(" add"); }
inline void __thiscall Remove(void*,U event) { Check(event==P(&socketObject));std::printf(" remove"); }
inline void __stdcall Wait(U milliseconds) {
    std::printf(" wait%u",milliseconds);
    Check(remaining && (milliseconds==100 || milliseconds==1000));
    if (!--remaining) B(self+(milliseconds==1000?8:16))=0;
}
inline int __stdcall Counter(std::int64_t* out) { *out=10000;return 1; }
inline int __stdcall Frequency(std::int64_t* out) { *out=1000;return 1; }
inline U __stdcall Read(U game) {
    std::printf(" read");
    // 0xa76da8 initializes only the low byte. The game writer sends all
    // four bytes, so provide a complete, defined game field on this host.
    Word(game+0x30)=sample.Game()?Bits(sample.i,0x30):B(game+0x30);
    if (!sample.Game()) return 0;
    *reinterpret_cast<unsigned short*>(game+0x44)=sample.GamePort();
    Word(game+0x14)=sample.Id();
    return 1;
}
inline void Prepare() {
    bvser32::Redirect();
    gsmadapter32::Field(0x10)=1;
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Wait));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Report));
    HookJump(0xf21edc,reinterpret_cast<void*>(Print));
    SetImport(0x10c5594,reinterpret_cast<void*>(Heap));
    SetImport(0x10c558c,reinterpret_cast<void*>(Reserve));
    SetImport(0x10c5590,reinterpret_cast<void*>(Dispose));
    SetImport(0x10c55b8,reinterpret_cast<void*>(MakeEvent));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseEvent));
    HookJump(0xefcb40,reinterpret_cast<void*>(Start));
    HookJump(0xefd8b0,reinterpret_cast<void*>(Join));
    HookJump(0xefd710,reinterpret_cast<void*>(Destroy));
    HookJump(0x4a7600,reinterpret_cast<void*>(Open));
    HookJump(0x5234a0,reinterpret_cast<void*>(WaitSet));
    HookJump(0x418730,reinterpret_cast<void*>(Add));
    HookJump(0x4188a0,reinterpret_cast<void*>(Remove));
    HookJump(0xaeea40,reinterpret_cast<void*>(Read));
    socketSlots[0]=P(reinterpret_cast<void*>(Release));
    socketSlots[1]=P(reinterpret_cast<void*>(Broadcast));
    socketSlots[2]=P(reinterpret_cast<void*>(Unicast));
    socketSlots[3]=P(reinterpret_cast<void*>(Pull));
    socketSlots[4]=P(reinterpret_cast<void*>(GetEvent));
    socketObject=P(socketSlots);
}
struct Original {
    alignas(8) U lan[0x58/4]{};
    explicit Original(Trial t) {
        sample=t;
        self=P(lan);
        Check(Call(0xaf6730,{},{self})==self);
        Check(Word(self)==0x13a2554 && Word(self+0x2c) && !Word(self+0x30));
    }
    ~Original() { Call(0xaf6800,{},{self});Check(!liveEvents); }
    void Address() {
        gsmgame::Record game;
        Word(P(&game)+0x38)=sample.Address();
        Word(P(&game)+0x3c)=sample.Id();
        Word(P(&game)+0x44)=sample.GamePort();
        U ip=0,port=0;
        Check(Call(0xaf7930,{self,0,0,0,P(&game)},{P(&ip),P(&port)})&255);
        std::printf(" ip%x:%u",ip,port);
    }
    void Show() {
        U first=Call(0xaf7900,{self});
        U second=Call(0xaf7a20,{self});
        std::printf(" state%u.%u.%u",Word(self+0x50),first&255,second&255);
    }
    void Find(bool present) {
        U ok=Call(0xaf6920,{0,present?self:0,0,0,self},{0,sample.Type()});
        std::printf(" find%u",ok&255);
    }
    void Stop() { Call(0xaf6a30,{0,self}); }
    void Begin() {
        gsmgame::Record game;
        Word(P(&game)+0x44)=sample.GamePort();
        U ok=Call(0xaf7a50,{0,self},{P(&game),sample.Type()});
        std::printf(" host%u",ok&255);
    }
    void Pump(bool finding) {
        remaining=sample.Rounds();
        U thread=Word(self+(finding?4:12));
        Check(thread!=0);
        U data=Word(thread+8);
        U ok=Call(Word(Word(data)+4),{0,data});
        B(self+(finding?8:16))=1;
        std::printf(" run%u",ok&255);
    }
    void Close() { Check(Call(0xaf7990,{0,self})&255); }
    void Inject(U type) { lanprovider::Inject(type); }
};
} // namespace lanprovider
