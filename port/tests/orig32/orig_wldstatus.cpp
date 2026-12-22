#include "blueprint.h"
#include "driver_orders.h"
#include "../wldstatus_fixture.h"

namespace wldstatus {
using clients::Byte;
using clients::W;
static Case plan;
static U signals;
static std::int64_t __cdecl Clock() { return 3072; }
static int __stdcall Signal(U event) { Check(event==901); ++signals; return 1; }
static bool __cdecl Block() { return Blocks(plan); }
static void __thiscall OnEject(U) { Eject(); }
static bool __thiscall OnDisconnect(U p) { Check(p==0x1234); Disconnect(); return true; }
static void __thiscall Broadcast(U,U* msg) {
    Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
}

struct Original {
    script32::State vm;
    U slots[28]{},manager=P(slots),send[2]{};
    local32::Driver driver{P(send),901};
    U view[0x570/4]{},v=P(view);
    U sources[4][9]{};
    explicit Original(Case p) {
        plan=p;
        signals=0;
        slots[17]=P(reinterpret_cast<void*>(Broadcast));
        slots[27]=P(reinterpret_cast<void*>(OnEject));
        Call(0x7f0970,{P(send),P(&manager)});
        W(0x18f0698)=driver.Address();
        W(0x18ca63c)=p.Session()?v:0;
        W(0x18ca640)=p.Events()?P(reinterpret_cast<void*>(Clear)):0;
        W(0x18ca644)=p.Events()?P(reinterpret_cast<void*>(Block)):0;
        driver.memory[2]=P(&manager);
        driver.Set(p.Beat(),57,0);
        if (p.Held()) Call(0x86a350,{0,driver.Address()});
        W(v+8)=W(v+12)=v+8;
        W(v+0x38)=p.Restart();
        Byte(v+0x480)=p.Current();
        W(v+0x484)=p.Depth();
        Byte(v+0x488)=p.Pending();
        Byte(v+0x489)=p.Requested();
        W(v+0x48c)=p.Initial();
        Byte(v+0x490)=p.Held();
        W(v+0x4ac)=P(sources);
        W(v+0x4b0)=W(v+0x4b4)=P(sources)+p.Count()*36;
        W(v+0x4b8)=p.Index();
        Byte(v+0x4bc)=p.Local();
        Byte(v+0x4bd)=p.Recording();
        Byte(v+0x4be)=p.Blocked();
        Byte(v+0x4bf)=p.Observe();
        Byte(v+0x4c8)=p.Over();
        Byte(v+0x560)=p.Current();
        W(v+0x564)=p.Manager()?0x1234:0;
        for (U j=0;j<p.Count();++j) {
            sources[j][0]=19+j;
            auto name=p.Name(j);
            Call(0x405770,{0,P(sources[j]+1)},{P(name.c_str()),U(name.size())});
        }
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        blueprint32::Run(vm,"seed={map='frozen'} mark=true");
        blueprint32::Get(P(vm.wrapper),view+0x460/4,"seed");
    }
    ~Original() {
        blueprint32::Release(view+0x460/4);
        for (U j=0;j<plan.Count();++j) Call(0x4034a0,{0,P(sources[j]+1)});
        W(0x18ca640)=W(0x18ca644)=W(0x18ca63c)=W(0x18f0698)=0;
    }
    void Query(U f,bool value) {
        Check(Call(f,{P(vm.wrapper)})==1 && W(W(vm.Get()+32)-4)==U(plan.Session() && value));
        Call(0x426690,{},{vm.Get(),1});
    }
    void Test(Case p) {
        Check(Call(0xa8dbf0)==(p.Session()?v:0));
        Check((Call(0xa8ce60)&255)==U(p.Events() && p.Menu()));
        Call(0xa8ce50);
        Query(0xa8e7d0,p.Local()); Query(0xa8e8d0,p.Recording());
        Query(0xa8e9d0,p.Blocked()); Query(0xa8ebb0,p.Observe());
        Check(Call(0xa8e430,{},{P(vm.wrapper)})==U(p.Session()));
        if (p.Session()) {
            Check(W(W(vm.Get()+32)-4)==U(p.Over()));
            Call(0x426690,{},{vm.Get(),1});
        }
        Check(Call(0xa8e6d0,{0,P(vm.wrapper)})==1);
        Check(*reinterpret_cast<float*>(W(vm.Get()+32)-4)==float(
            !p.Session() || p.Index()==255 ? 0:p.Index()+1));
        Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,p.Script());
        Report(blueprint32::Result(vm),Call(0xbc12d0,{v})&255);
        if (p.i&32) {
            Call(0x46f8c0,{},{vm.Get(),P("mark")});
            Check(!Call(0xa8f0c0,{P(vm.wrapper)}));
            Call(0x426690,{},{vm.Get(),1});
            Check(!Call(0xa8e1c0));
            Check(!Call(0xa8ef10));
        } else blueprint32::Run(vm,"DeactivateUI(true) SessionRequestPause() SessionEndGame()");
        std::printf(" %u",Call(0xbc12d0,{v})&255);
        std::int64_t release;
        std::memcpy(&release,driver.memory+0x50/4,8);
        State(int(W(v+0x484)),Byte(v+0x480),Byte(v+0x488),Byte(v+0x489),Byte(v+0x490),
              W(v+0x48c),Call(0xa89d60,{v})&255,release,driver.Pending(),signals);
        Check(!vm.Top());
    }
};
void Prepare() {
    clients::Init();
    HookJump(0xb81330,reinterpret_cast<void*>(Clock));
    HookJump(0xad6d80,reinterpret_cast<void*>(OnDisconnect));
    SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
    for (U f:{0x1066560,0x108d780,0x108d790,0x108d7a0,0x108d7b0,0x108d7c0,
              0x108d7d0,0x108d7e0,0x108d7f0,0x108d800,0x108d810,0x108d830,
              0x108d840,0x108d860,0x108d870,0x108d890}) Call(f);
}
} // namespace wldstatus
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    wldstatus::Prepare();
    return wldstatus::Run<wldstatus::Original>(argc,argv);
}
