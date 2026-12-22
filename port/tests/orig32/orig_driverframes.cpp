#include "bvser.h"
#include "client32.h"
#include "engine_stats.h"
#include "time_bar.h"
#include "../driverframes_fixture.h"

namespace driverframes {
using clients::W;
using clients::Byte;
struct Original : Script {
    U memory[0x170/4]{},world[0x920/4]{},driver=P(memory),sim=P(world);
    U clientMethods[28]{},client=P(clientMethods),marshaller[2]{};
    U appMethods[23]{},app=P(appMethods);
    stats32::Node sync{};
    static inline Original* self=nullptr;
    static void Locked() { Check(W(self->driver+0x30)!=0); }
    static void Unlocked() { Check(!W(self->driver+0x30)); }
    static std::int64_t __cdecl Clock() { return ticks; }
    static void __thiscall OnEject(U p) {
        Locked();
        Check(p==P(&self->client));
        std::printf(" E");
    }
    static void __thiscall OnPoll(U p) {
        Locked();
        Check(p==P(&self->client));
        self->Poll();
    }
    static void __thiscall OnBroadcast(U p,U msg) {
        Locked();
        Check(p==P(&self->client));
        clients::Message(msg);
    }
    static int __stdcall Signal(U event) {
        Locked();
        if (event==901) self->Wake();
        else { Check(event==902); self->Event(true); }
        return 1;
    }
    static int __stdcall Reset(U event) {
        Locked();
        Check(event==902 && !W(self->driver+0xb8));
        self->Event(false);
        return 1;
    }
    static bool __thiscall OnPending(U) { Unlocked();return self->Pending(); }
    static void __thiscall OnDispatch(U) { Unlocked();self->Dispatch(); }
    static bool __thiscall OnIdle(U) { Unlocked();return self->Idle(); }
    static U __stdcall OnSleep(U ms,int alertable) {
        Unlocked();
        Check(alertable==1);
        if (self->Sleep(ms)) {
            if (self->acquiring) W(self->driver+0x98)=1;
            else self->Push();
        }
        return 0;
    }
    // Supply a frame at the publisher boundary. The driver takes ownership
    // of the original frame and reads its checksum from the simulated ring.
    static U __stdcall Build(U sim,U out,U input) {
        Unlocked();
        Check(sim==self->sim && input==self->driver+0x108);
        Check(W(input)==U(self->Focus()) && Byte(input+0x14)==self->Flag());
        U frame=Call(0xefe00e,{},{0x258});
        Check(frame!=0);
        std::memset(reinterpret_cast<void*>(frame),0,0x258);
        Check(Call(0x892150,{},{frame})==frame);
        W(frame)=self->beat;
        W(frame+4)=W(input);
        W(frame+0x1ec)=U(self->PausedBy());
        Byte(frame+0x1ff)=self->Stopped();
        U slot=sim+0xb8+16*(self->beat&127);
        if (!(self->beat%50)) {
            Call(0xb7fcd0,{0,0,0,0,sim+0x58,slot});
            Call(0xb7f3f0,{sim+0x58});
        } else std::memset(reinterpret_cast<void*>(slot),0,16);
        W(sim+0x918)=self->beat+1;
        ticks+=self->Cost();
        W(out)=frame;
        return out;
    }
    static void Setup() {
        bvser32::Redirect();
        clients::Init();
        bartest::Init();
        HookJump(0xb81330,reinterpret_cast<void*>(Clock));
        HookJump(0x87a3c0,reinterpret_cast<void*>(Build));
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        SetImport(0x10c54c0,reinterpret_cast<void*>(Reset));
        SetImport(0x10c54f4,reinterpret_cast<void*>(OnSleep));
    }
    void Begin() {
        self=this;
        appMethods[19]=P(reinterpret_cast<void*>(OnPending));
        appMethods[20]=P(reinterpret_cast<void*>(OnDispatch));
        appMethods[22]=P(reinterpret_cast<void*>(OnIdle));
        W(0x157841c)=P(&app);
        W(0x18f91a8)=P(&sync);
        clientMethods[17]=P(reinterpret_cast<void*>(OnBroadcast));
        clientMethods[18]=P(reinterpret_cast<void*>(OnPoll));
        clientMethods[27]=P(reinterpret_cast<void*>(OnEject));
        Call(0x7f0970,{P(marshaller),P(&client)});
        W(driver)=0x13808a4;
        W(driver+4)=sim;
        W(driver+8)=P(&client);
        W(driver+0x1c)=~0u;
        W(driver+0x28)=P(marshaller);
        auto epoch=Epoch();
        std::memcpy(memory+0x40/4,&epoch,8);
        W(driver+0x48)=901;
        W(driver+0xbc)=902;
        Check(Call(0x868f40,{0,driver})==P(&client));
        Check(Call(0x868f50,{0,driver})==902);
        Call(0xb7f3f0,{sim+0x58});
        Call(0x873510,{driver+0xc8});
        Call(0x873510,{driver+0x108});
        Call(0x86e660,{0,0,0,0,driver+0x9c});
    }
    ~Original() {
        Call(0x8696c0,{driver+0x9c});
        Call(0x8696d0,{0,0,0,0,driver+0x108});
        Call(0x8696d0,{0,0,0,0,driver+0xc8});
        W(0x157841c)=W(0x18f91a8)=0;
        self=nullptr;
    }
    std::int64_t Stamp(U offset) {
        std::int64_t value;
        std::memcpy(&value,memory+offset/4,8);
        return value;
    }
    void Eject() {
        Call(0x869930,{0,driver});
        Unlocked();
        Check(Stamp(0x60)==ticks-Epoch());
    }
    void Acquire() {
        W(driver+0x98)=3;
        Check(Call(0x86c700,{0,driver})==sim);
        Check(W(driver+0xc4)==1 && Byte(driver+0xc0));
        Call(0x86c820,{0,driver});
        Check(W(driver+0xc4)==0);
    }
    void Push() {
        W(driver+0xc8)=U(Focus());
        Byte(driver+0xdc)=Flag();
        U lock[]{driver+0x30,0};
        Call(0x40ee70,{0,P(lock)});
        Call(0x86c3c0,{0,0,0,0,0,driver},{P(lock)});
        Locked();
        Check(lock[1] && W(sim+0x918)==++beat);
        Call(0x40f090,{0,P(lock)});
        Unlocked();
        ++step;
    }
    void Trace() {
        bool ready=bool(Call(0x86a480,{0,driver})&255);
        State(W(driver+0x1c),Stamp(0x50),ready,U(sync.mValue));
    }
    void CheckSynchronous() {
        W(driver+0x98)=2;
        Byte(0x1526a1e)=1;
        Call(0x86a120,{0,driver});
        Byte(0x1526a1e)=0;
        Check(W(driver+0x98)==2);
    }
    void Take(bool) {
        U frame=0;
        Check(Call(0x86a4f0,{0,driver},{P(&frame)})==P(&frame));
        Unlocked();
        Received(W(frame),W(frame+4),int(W(frame+0x1ec)),Byte(frame+0x1ff));
        Call(0x86e8f0,{P(&frame)});
    }
    void Stop() { W(driver+0x98)=4; }
};
} // namespace driverframes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    driverframes::Original::Setup();
    int rc=driverframes::Cases<driverframes::Original>(argc,argv);
    bartest::Finish();
    return rc;
}
