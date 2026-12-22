#include "ai_brain_lua.h"
#include "console.h"
#include "unit_runtime.h"
#include "../simchunk_fixture.h"

namespace simchunk {
using bvser32::Word;
static int __stdcall Counter(std::int64_t* out) { *out=0; return 1; }
static void __cdecl Capture(const console32::Args* args) {
    for (auto* p=args->begin;p!=args->end;++p) Message(p->c_str());
}
struct Original {
    script32::State vm;
    alignas(8) U data[0xb70/4]{},sim=P(data),names[3][9]{};
    U sizes[3]{0,49,33},map[6]{P(sizes),0,0,0,48,32};
    unit32::Unit unit;
    console32::Command capture;
    Original() {
        console32::MakeCommand(capture,"Probe89","",P(reinterpret_cast<void*>(Capture)));
        for (U f:{0x1080110,0x10803d0,0x10804b0}) Call(f);
        console32::TempText name("SimLua");
        U cmd=Call(0x861f70,{},{P(&name)});
        Check(cmd==0x18e5130 && Word(cmd+12)==0x893780 && !(Word(cmd+8)&255));
        U first=Word(0x152933c);
        for (U f:{0x10800c0,0x10800d0,0x10801c0,0x10801d0}) Call(f);
        for (U p=Word(0x152933c);p!=first;p=Word(p+16)) {
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(p+4)),
                reinterpret_cast<const char*>(Word(p+8)),reinterpret_cast<const char*>(Word(p+12)));
            Call(Word(Word(p)),{0,p},{P(vm.wrapper)});
        }
        Word(sim)=0x1381b24;
        Word(sim+0x8d0)=P(map);
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(Word(vm.Get())+0x22c)=sim;
        Word(sim+0x948)=P(names);
        Word(sim+0x94c)=P(names+3);
        for (U i=0;i<3;++i) stats32::Init(*reinterpret_cast<stats32::Text*>(names[i]+1),players[i]);
        Call(0xb7f3f0,{sim+0x58});
        blueprint32::Run(vm,init);
        Call(0x4fb060,{},{unit.Entity()});
        unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"unit");
        Word(0x18ca790)=10000000;
        Word(0x18ca794)=0;
        Word(0x18ca78c)=floats::Bits(1e-7f);
    }
    ~Original() {
        Call(0x4fb400,{},{unit.Entity()});
        Word(Word(vm.Get())+0x22c)=0;
        for (auto& name:names) Call(0x4034a0,{0,P(name+1)});
        for (U off:{0x90c,0x9fc,0xaac}) if (Word(sim+off)) Call(0xbbc8a0,{},{Word(sim+off)});
        for (U f:{0x10b2400,0x10b2320,0x10b22b0}) Call(f);
        console32::Destroy(capture);
    }
    void Run(Trial x) {
        Word(sim+0x954)=x.Sender();
        *reinterpret_cast<unsigned char*>(sim+0x906)=x.Cheats();
        Word(sim+0x920)=x.Tick();
        Word(0x18ca798)=U(x.Clock());
        Word(0x18ca79c)=U(x.Clock()>>32);
        blueprint32::Run(vm,start);
        for (auto* name:{"tick","elapsed"}) {
            Call(0x46f8c0,{},{vm.Get(),P(name)});
            U top=Word(vm.Get()+0x20);
            Check(Word(top-8)==3);
            Show(Word(top-4));
            Call(0x426690,{},{vm.Get(),1});
        }
        Check(Call(0x894a90,{0,0,0,0,P(vm.wrapper)})==1);
        Check(Word(Word(vm.Get()+0x20)-4)==floats::Bits(float(x.Tick())));
        Call(0x426690,{},{vm.Get(),1});
        Call(0xecf870,{},{vm.Get(),P("Probe89")});
        Check(!Call(0x893740,{P(vm.wrapper)}));
        Call(0x426690,{},{vm.Get(),1});
        U members[]{unit.Entity()},selected[]{0,0,P(members),P(members+x.Selected())};
        Call(0x861fa0,{},{sim,P(x.Command()),0,0,P(selected)});
        Call(0x861fa0,{},{sim,P(x.Debug()),0,0,P(selected)});
        floats::Print(*reinterpret_cast<U(*)[4]>(map+2));
        blueprint32::Run(vm,finish);
        std::printf("%s ",blueprint32::Result(vm).c_str());
        for (U p=Word(sim+0x90c);p<Word(sim+0x910);p+=4) Show(Word(p));
        for (U p=Word(sim+0xaac);p<Word(sim+0xab0);p+=sizeof(stats32::Text)) {
            Message(reinterpret_cast<stats32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Word(sim+0xab0)=Word(sim+0xaac);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        floats::Print(digest);
        Show(vm.Top());
    }
};
} // namespace simchunk

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(simchunk::Counter));
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    console32::PrepareOutput();
    HookJump(0xeff37c,reinterpret_cast<void*>(std::atoi));
    Call(0x417a30);
    Call(0x420030);
    int status=simchunk::Cases<simchunk::Original>(argc,argv);
    console32::FinishCommands();
    return status;
}
