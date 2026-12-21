#pragma once
#include "script_task.h"
#include "unit_runtime.h"
#include "commandtask.h"
#include "../cmdteleport_fixture.h"

namespace cmdteleport {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Navigator {
    U* vt;
    U prev=P(&prev),next=P(&prev);
    static void __thiscall Abort(Navigator*,bool force) { Show(0x100+force); }
    static void __thiscall SetMoving(Navigator*,bool moving) { Show(0x200+moving); }
    Navigator() {
        static U methods[20]{};
        methods[8]=P(reinterpret_cast<void*>(Abort));methods[17]=P(reinterpret_cast<void*>(SetMoving));
        vt=methods;
    }
};
// The original runtime_error handlers release the caught exception through
// its second slot and return the address of the enclosing function's cleanup.
struct Error {
    U* vt;
    U calls=0;
    static void __thiscall Release(Error* e) { ++e->calls; }
};
// Supply the caught exception slots in the two x86 frames without unwinding
// through the test process's C++ runtime.
__attribute__((naked)) static U __cdecl Catch(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $24,%esp\n\t"
                     "movl 12(%ebp),%eax\n\tmovl %eax,-20(%ebp)\n\tmovl %eax,-24(%ebp)\n\t"
                     "call *8(%ebp)\n\tleave\n\tret");
}
inline void TestCatch(U address,U continuation) {
    U vt[]{0,P(reinterpret_cast<void*>(Error::Release))};
    Error error{vt};
    Check(Catch(address,P(&error))==continuation && error.calls==1);
}

struct Original {
    script32::State vm;
    unit32::Unit unit,other;
    U u=unit.Obj(),v=other.Obj(),sim[0xb70/4]{},s=P(sim),map[0x1570/4]{};
    U bp[0x920/4]{0x135aef0},army[0x200/4]{0x137c9bc};
    U costs[4]{0x100010,256},regions[4]{0x100010,256};
    U costRef[2]{P(costs),100},regionRef[2]{P(regions),100},handles[12]{};
    U grids[5]{0,P(handles),P(handles+6),P(handles+6),P(handles+12)},manager=P(grids);
    unsigned char region[256]{},cost[256]{};
    U queue[12]{},entry[2]{},cmd[0x160/4]{},agent[0x120/4]{},a=P(agent),desc[16]{};
    U group[0x100/4]{},owner=P(group),stage[5]{},thread[7]{},task,motion[0x1f0/4]{u};
    Navigator nav;
    command32::Task parent{};
    Original() {
        Check(!vm.Run(script));
        Word(0x18ca52c)=s;Word(s+0x8d0)=P(map);Word(s+0x8dc)=P(vm.wrapper);Word(s+0x92c)=P(&manager);
        for (U i=0;i<6;++i) { handles[i]=P(regionRef);handles[6+i]=P(costRef); }
        regions[3]=P(region);costs[3]=P(cost);map[4]=map[5]=16;
        queue[4]=P(entry);queue[5]=P(entry)+8;entry[0]=P(cmd)+4;
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Prepare(const Trial& d) {
        unit=unit32::Unit{};other=unit32::Unit{};
        std::memset(region,1,sizeof region);
        std::memset(cost,d.mode==8?255:1,sizeof cost);
        std::memset(group,0,sizeof group);std::memset(agent,0,sizeof agent);
        std::memset(motion,0,sizeof motion);motion[0]=u;
        Word(s+0x920)=d.tick;
        for (U obj:{u,v}) {
            Call(0x4fb060,{},{obj+8});unit32::SetupEntity(obj+8,true);
            scripttask32::Attach(vm,obj+8,obj==u?"actor":"source");
            Word(obj+0x1ac)=s;Word(obj+0x19c)=P(bp);Word(obj+0x1b0)=P(army);
        }
        Word(P(bp)+0x7f4)=Bits(d.time);Word(P(bp)+0x664)=Bits(d.cooldown);
        Word(u+0xa0)=Bits(.25f);Word(u+0xa4)=Bits(.5f);Word(u+0xa8)=Bits(-.75f);Word(u+0xac)=Bits(1);
        Word(u+0xb0)=Bits(2);Word(u+0xb8)=Bits(3);
        Word(u+0x35c)=d.path;Word(u+0x30c)=d.previous;
        Word(u+0x318)=d.immobile?2:0;Word(u+0x730)=Bits(d.range);
        Word(u+0x75c)=P(queue);Byte(P(cmd)+0x14b)=1;
        if (d.nav) Word(u+0x858)=P(&nav);
        if (d.motion) Word(u+0x758)=P(motion);
        Word(u+0x768)=a;Word(a+8)=P(desc);Word(a+0xac)=P(costRef);Word(a+0xb0)=P(regionRef);
        Word(a+12)=Bits(2);Word(a+16)=Bits(3);Word(a+0x19)=Cell(2,3);
        Word(a+0x28)=d.id%6;Byte(P(desc)+0x35)=d.path;
        Word(owner+0x58)=Bits(d.bonus);Byte(owner+10)=0x55;
        if (d.group) Word(a+0x44)=P(&owner);
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,0});
    }
    void Begin(const Trial& d) {
        Prepare(d);
        Check(CallSSE(0x6f95a0,{u})==Bits(d.range));
        U target[8]{},point[]{Bits(d.x),Bits(3.75f),Bits(d.z)};
        Call(0x6a0b70,{P(target),P(point)});
        task=Call(0x6f9ff0,{},{P(&parent),P(target),d.self?u:v,u+0xa0,d.check});
        Check(Word(task)==0x136a3a4 && Word(task+0x58)==P(cmd) && Word(task+0x28)==P(&parent.result));
        Check(Word(task+0x50)==(d.self?u:v)+4 && thread[4]==task);
        Check(!std::memcmp(reinterpret_cast<void*>(task+0x30),target,0x1d));
        Show(Byte(task+0x70));Show(Byte(task+0x71));Show(Word(task+0x78));
        Snapshot();
    }
    int State() { return int(Word(task+0x24)); }
    void Snapshot() {
        Show(State());Show(Word(task+0x74));Show(Word(task+0x6c));
        Show(Word(u+0x318));Show(Word(u+0x330));
        Show(Byte(P(cmd)+0x14b));Show(Byte(owner+10));
    }
    int Step() { int d=int(Call(0x6f9760,{0,task}));Show(d);Snapshot();return d; }
    void Advance(int d) { Word(s+0x920)+=d; }
    void Kill() { Byte(v+0x18d)=1; }
    void DestroySource() { Byte(v+0x1a9)=1; }
    void Release() { Word(u+0x318)&=~2u; }
    void Unknown() { Word(task+0x24)=7; }
    bool Moved() {
        U child=thread[4];if (child==task) return false;
        Check(Word(child)==0x1369d9c && Word(child+0x54)==task);
        Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
        Call(0x6eadb0,{0,child},{1});Check(thread[4]==task);return true;
    }
    void End() {
        Call(0x6f9600,{0,task},{1});
        Show(parent.result);Show(Word(u+0x318));Show(Word(u+0x330));
        Show(Word(u+0x30c));Show(Byte(P(motion)+0x90));
        for (U off:{0x18,0x1c,0x20}) Show(Word(P(motion)+off));
        Show(Byte(a+0x18));Show(Word(owner+0x1c));
        Call(0x6f95b0,{P(motion)});Check(Byte(P(motion)+0x90));
        Finish();
    }
    void Finish() {
        Check(!Word(u+4) && !Word(v+4) && thread[4]==P(&parent));
        parent.Drop();Call(0x408570,{},{P(thread)});
        for (U obj:{u,v}) Call(0x4fb400,{},{obj+8});
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace cmdteleport
