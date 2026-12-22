#include "driver_orders.h"
#include "console.h"
#include "../uipause_fixture.h"

namespace uipause {
using clients::W;
using clients::Byte;
static U signals=0;
static int __stdcall Signal(U event) { Check(event==901); ++signals; return 1; }
static std::int64_t __cdecl Clock() { return 3072; }
struct Original {
    U slots[18]{},manager=P(slots),send[2]{};
    local32::Driver driver{P(send),901};
    U view[0x550/4]{},v=P(view);
    U callbacks[1]{P(reinterpret_cast<void*>(Change))};
    U first[4]{P(callbacks),v+8,P(second+1),1};
    U second[4]{P(callbacks),P(first+1),v+8,2};
    static void __thiscall Change(U listener,bool value) { Notify(W(listener+12),value); }
    static void __thiscall Broadcast(U,U* msg) {
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
    explicit Original(Plan p) {
        if (!p.i) {
            auto* cmd=console32::FindCommand(name);
            Check(cmd);
            std::printf(" %s %s",cmd->name,cmd->help);
        }
        slots[17]=P(reinterpret_cast<void*>(Broadcast));
        Call(0x7f0970,{P(send),P(&manager)});
        signals=0;
        W(0x18f0698)=driver.Address();
        W(0x18ca63c)=p.Session()?v:0;
        driver.Set(p.Beat(),57,0);
        if (p.Held()) Call(0x86a350,{0,driver.Address()});
        W(v+8)=p.Events()?P(second+1):v+8;
        W(v+12)=p.Events()?P(first+1):v+8;
        Byte(v+0x480)=p.Current();
        W(v+0x484)=p.Depth();
        Byte(v+0x488)=p.Pending();
        Byte(v+0x489)=p.Requested();
        W(v+0x48c)=p.Initial();
        Byte(v+0x490)=p.Held();
        Byte(v+0x4bc)=p.Local();
        Byte(v+0x4be)=p.Blocked();
    }
    ~Original() { W(0x18ca63c)=W(0x18f0698)=0; }
    void Toggle() { console32::ExecuteCommand(name); }
    void Request(bool value) { Call(value?0xa89c80:0xa89d30,{v}); }
    void Pause() { Call(0xa89be0,{v}); }
    void Resume() { Call(0xa89d50,{v}); }
    // Reproduce the two field updates at 0xa8b079 and 0xa8b66e. The
    // corresponding port test delivers a frame to UserFrameReceiver.
    void Frame(U beat,int pausedBy) {
        Byte(v+0x480)=pausedBy!=-1;
        if (Byte(v+0x488) && !((beat-W(v+0x48c))>>31)) Byte(v+0x488)=0;
    }
    void Trace() {
        std::int64_t release;
        std::memcpy(&release,driver.memory+0x50/4,8);
        State(int(W(v+0x484)),Call(0xa89d90,{v})&255,Byte(v+0x488),Byte(v+0x489),Byte(v+0x490),
              W(v+0x48c),Call(0xa89d60,{v})&255,release,driver.Pending(),signals);
    }
};
} // namespace uipause
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    console32::SetupCommands();
    HookJump(0xb81330,reinterpret_cast<void*>(uipause::Clock));
    SetImport(0x10c55b4,reinterpret_cast<void*>(uipause::Signal));
    Call(0x108ad20);
    int result=uipause::Run<uipause::Original>(argc>1?std::atoi(argv[1]):512);
    Call(0x10bc730);
    uipause::Check(!console32::FindCommand(uipause::name));
    console32::FinishCommands();
    return result;
}
