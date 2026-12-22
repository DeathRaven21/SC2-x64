#include "script_state.h"
#include "engine_stats.h"
#include "../driverstep_fixture.h"

namespace driverstep {
inline U& W(U address) { return *reinterpret_cast<U*>(address); }
struct Original : Script {
    script32::State vm;
    U memory[0x1f0/4]{},world[0x8e0/4]{},driver=P(memory);
    U methods[23]{},client=P(methods),collections=0;
    stats32::Node stat{};
    static inline Original* self=nullptr;
    static std::int64_t __cdecl Clock() { return ticks; }
    static void __cdecl OpenScope() {}
    static void __stdcall CloseScope(U) {}
    static void __stdcall DelayCall(U ms) {
        Check(!W(self->driver+0x30));
        self->Wait(ms);
    }
    static void __thiscall OnSpeed(U p,int limit) {
        Check(p==P(&self->client) && W(self->driver+0x30));
        self->Speed(limit);
    }
    static void __thiscall OnDispatch(U p,U beat) {
        Check(p==P(&self->client) && !W(self->driver+0x30) && W(self->driver+0x20)==beat+1);
        self->Dispatch(beat);
        if (self->Pressure()) {
            U before=self->Bytes();
            Check(!self->vm.Run(pressure));
            Check(self->Bytes()>=3*before);
        }
    }
    // The driverframes fixture tests the publisher separately. Its paused
    // result is the only output consumed by the speed adjustment.
    static void __stdcall Publish(U lock) {
        Check(W(lock)==self->driver+0x30 && W(lock+4) && W(self->driver+0x30));
        W(self->driver+0x68)=self->Paused() || self->Stopped();
    }
    static U __cdecl Collect(U state,U what,U data) {
        if (self && state==self->vm.Get()) {
            Check(!W(self->driver+0x30) && data==1);
            Check(what==(self->collections ? 2u:11u));
            ++self->collections;
        }
        return Call(0xed8960,{},{state,what,data});
    }
    U Bytes() {
        auto state=vm.Get();
        U count=(Call(0xed8960,{},{state,3,0})<<10)+Call(0xed8960,{},{state,4,0});
        Check(count==W(W(state+4)+4));
        return count;
    }
    static void Setup() {
        HookJump(0xb81330,reinterpret_cast<void*>(Clock));
        HookJump(0x5190e0,reinterpret_cast<void*>(OpenScope));
        HookJump(0x5191a0,reinterpret_cast<void*>(CloseScope));
        HookJump(0x86c3c0,reinterpret_cast<void*>(Publish));
        HookJump(0xecf080,reinterpret_cast<void*>(Collect));
        SetImport(0x10c54b0,reinterpret_cast<void*>(DelayCall));
    }
    static bool Limit(U current,U baseline,float factor) {
        U state[18]{},memory[2]{0,current},gc[27]{};
        state[1]=P(memory);state[17]=P(gc);gc[26]=baseline;
        return Call(0xed05c0,{},{P(state),floats::Bits(factor)})&255;
    }
    void Begin() {
        W(0x18ca790)=Frequency();
        W(0x18ca78c)=floats::Bits(TickDuration());
        W(0x18f91a4)=P(&stat);
        U timer[4]{};
        Check(Call(0x873170,{P(&stat),0,0,0,P(timer)})==P(timer));
        ticks+=13;
        Call(0x873150,{0,0,0,0,0,P(timer)});
        Check(U(stat.mValue)==floats::Bits(float(13.*TickDuration()*1000.)));
        stat.mValue=0;
        methods[16]=P(reinterpret_cast<void*>(OnSpeed));
        methods[22]=P(reinterpret_cast<void*>(OnDispatch));
        W(driver+4)=P(world);
        W(driver+8)=P(&client);
        W(driver+0x20)=1;
        W(driver+0x1ec)=10;
        W(P(world)+0x8dc)=P(vm.wrapper);
        Check(!vm.Run(init));
        Call(0xed8960,{},{vm.Get(),2,1});
        auto state=vm.Get();
        auto& baseline=W(W(state+0x44)+0x68);
        U bytes=Bytes();
        Check(bytes==baseline);
        baseline=bytes/3;
        Check(Call(0xed05c0,{},{state,floats::Bits(3.f)})&255);
        ++baseline;
        Check(!(Call(0xed05c0,{},{state,floats::Bits(3.f)})&255));
        baseline=bytes;
        Call(0xed8960,{},{state,0,0});
        self=this;
    }
    ~Original() {
        self=nullptr;
        W(0x18f91a4)=0;
    }
    void Advance() {
        W(0x18ca524)=Delay();
        U lock[]{driver+0x30,0};
        Call(0x40ee70,{0,P(lock)});
        Call(0x86c110,{0,driver},{P(lock)});
        Check(lock[1] && W(driver+0x30));
        Call(0x40f090,{0,P(lock)});
        Check(collections==(Pressure()?2u:0u));
        if (Pressure()) {
            Check(Bytes()==W(W(vm.Get()+0x44)+0x68));
            Check(!vm.Run(verify));
        }
        Check(!vm.Top());
        collections=0;
    }
    void Status() {
        Trace(W(driver+0x1d8),W(driver+0x1dc),
              floats::FromBits(CallSSE(0x86e820,{0,0,0,0,driver+0x170})),
              W(driver+0x1e0),W(driver+0x1e4),W(driver+0x1e8),int(W(driver+0x1ec)),U(stat.mValue));
    }
};
} // namespace driverstep
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    driverstep::Original::Setup();
    return driverstep::Cases<driverstep::Original>(argc,argv);
}
