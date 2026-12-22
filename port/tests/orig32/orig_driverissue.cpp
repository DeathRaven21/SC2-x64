#include "client32.h"
#include "time_bar.h"
#include "../driverissue_fixture.h"

namespace driverissue {
using clients::W;
using clients::Byte;
struct Original : Script {
    U words[0x1f0/4]{},driver=P(words),methods[23]{},client=P(methods),send[2]{};
    static inline Original* self=nullptr;
    static std::int64_t __cdecl Clock() { return ticks; }
    static void __thiscall Name(U text) { Check(!std::strcmp(reinterpret_cast<char*>(text),"Issue")); }
    static U __stdcall Thread() { return 732; }
    static int __stdcall Priority(U thread,int priority) {
        Check(thread==732 && priority==2);
        return 1;
    }
    static void Locked(U p) { Check(p==P(&self->client) && W(self->driver+0x30)); }
    static void __thiscall OnPoll(U p) { Locked(p);self->Poll(); }
    static void __thiscall OnBroadcast(U p,U message) { Locked(p);clients::Message(message); }
    static int __thiscall OnSpeed(U p) { Locked(p);std::printf(" G");return self->Speed(); }
    static U __thiscall OnPartial(U p,U out) {
        Locked(p);
        std::printf(" Q");
        W(out)=self->Partial();
        return out;
    }
    static U __thiscall OnAvailable(U p,U out) {
        Locked(p);
        std::printf(" A");
        W(out)=self->Available();
        return out;
    }
    static U __stdcall OnWait(U event,U ms) {
        Check(event==303 && !W(self->driver+0x30));
        if (self->Wait(ms)) Byte(self->driver+0x58)=1;
        return 0;
    }
    static void Setup() {
        clients::Init();
        bartest::Init();
        HookJump(0xb81330,reinterpret_cast<void*>(Clock));
        HookJump(0xb83ba0,reinterpret_cast<void*>(Name));
        SetImport(0x10c5574,reinterpret_cast<void*>(Thread));
        SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
        SetImport(0x10c55ac,reinterpret_cast<void*>(OnWait));
    }
    void Store(U offset,std::int64_t value) { std::memcpy(words+offset/4,&value,8); }
    void Run() {
        self=this;
        W(0x18ca790)=Frequency();
        W(0x18ca78c)=floats::Bits(1.f/Frequency());
        W(0x1526cbc)=floats::Bits(Lag());
        W(0x18ca520)=U(Debug());
        methods[14]=P(reinterpret_cast<void*>(OnSpeed));
        methods[17]=P(reinterpret_cast<void*>(OnBroadcast));
        methods[18]=P(reinterpret_cast<void*>(OnPoll));
        methods[20]=P(reinterpret_cast<void*>(OnPartial));
        methods[21]=P(reinterpret_cast<void*>(OnAvailable));
        Call(0x7f0970,{P(send),P(&client)});
        W(driver)=0x13808a4;
        W(driver+8)=P(&client);
        W(driver+0x1c)=Presented();
        W(driver+0x20)=1;
        W(driver+0x24)=Issued();
        W(driver+0x28)=P(send);
        W(driver+0x3c)=Held();
        Store(0x40,Epoch());
        W(driver+0x48)=303;
        Store(0x50,Released());
        Store(0x60,Pending());
        Byte(driver+0x68)=Paused();
        W(driver+0x98)=Phase();
        W(driver+0xb8)=Depth();
        Begin();
        Call(0x869c20,{0,driver});
        Check(!W(driver+0x30));
        std::int64_t pending;
        std::memcpy(&pending,words+0x60/4,8);
        Trace(W(driver+0x24),pending,W(driver+0x98),W(bartest::thread+12));
        self=nullptr;
    }
};
} // namespace driverissue
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    driverissue::Original::Setup();
    int rc=driverissue::Cases<driverissue::Original>(argc,argv);
    bartest::Finish();
    return rc;
}
