#include "army_console.h"
#include "ai_brain_lua.h"
#include "influence_map.h"
#include "sim_unit_map.h"
#include "unit_runtime.h"
#include "../army_tick_fixture.h"

namespace armytick {
using namespace aibrain32;
struct Rules {
    U* table=methods;
    U methods[51]{},calls=0;
    category32::Category empty{};
    static U __thiscall Lookup(Rules* self,const char* name) {
        Check(!std::strcmp(name,"MASSEXTRACTION"));++self->calls;
        return P(&self->empty);
    }
    Rules() { methods[50]=P(reinterpret_cast<void*>(Lookup));empty.Init(); }
    ~Rules() { empty.Reset(); }
};
struct Original {
    script32::State vm;
    Brain brain;
    Stats stats{brain};
    Rules rules;
    U data[0xb70/4]{},army[0x310/4]{0x137c9bc},econ[33]{},request[8]{};
    U s=P(data),a=P(army),e=P(econ),p=P(stats.data),dirty=s+0xae8;
    U armies[1]{a};
    U stage[6][5]{},tasks[6][8]{},methods[2]{};
    U bp[3][0x654/4]{};
    unit32::Unit units[3];
    unitmap32::DB<3> db;
    armyconsole32::Slots vars{s};
    influence32::Map imap;
    U graph[9]{},sentinel[22]{};
    std::uint16_t samples[65*33]{};
    U heights[3]{P(samples),65,33},map[6]{P(heights),0,0,0,64,32};
    U pulse=0;
    static int __thiscall Execute(U* t) {
        Number(t[6]);
        if (t[6]==3) Word(t[7]+0x308)=Bits(floats::FromBits(Word(t[7]+0x308))+.25f);
        return 1;
    }
    Original() {
        Apply(vm);blueprint32::Run(vm,setup);brain.Attach(vm,"brain");
        brain.At(0x34)=a;brain.At(0xcc)=s;
        Word(a+0x268)=s;Word(a+0x26c)=P(&brain);Word(a+0x274)=e;Word(a+0x2b4)=p;
        Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x9cc)=P(&db);
        Word(s+0x938)=P(armies);Word(s+0x93c)=P(armies+1);Word(s+0x8f4)=P(graph);
        Word(s+0x8dc)=P(vm.wrapper);Word(dirty)=Word(dirty+4)=dirty;
        graph[7]=P(sentinel);sentinel[0]=sentinel[1]=sentinel[2]=P(sentinel);sentinel[21]=0x101;
        Call(0xb7f3f0,{s+0x58});
        for (U j=0;j<3;++j) {
            Call(0x402ec0,{0,a+0xe0+32*j});
            auto u=units[j].Obj();
            Word(u+0x198)=db.nodes[j].key=10+j;db.nodes[j].value=u+8;
            Word(u+0x19c)=P(bp[j]);Word(u+0x1ac)=s;
        }
        Call(0x8a2f60,{e});Word(e)=s;Word(e+4)=0;Word(e+0x78)=0;
        for (U j:{8,10,12}) econ[j]=63;
        U demand[]{Bits(25),Bits(80),Bits(4)};
        Call(0x8a5240,{P(request),P(demand)},{e});
        methods[1]=P(reinterpret_cast<void*>(Execute));
        for (U j=0;j<6;++j) {
            auto st=P(stage[j]),task=P(tasks[j]);
            brain.At(0xdc+j*4)=st;
            Call(0x408d00,{st});Call(0x4080f0,{0,0,0,0,task,0});
            Word(task)=P(methods);tasks[j][6]=j;tasks[j][7]=a;
            Call(0x408e30,{0,0,0,0,task,st},{0});
        }
        imap.Init(s,a);
        pulse=Call(0x64fd20,{0,p},{P("test")});
        Call(0x41b360,{0,0,pulse,0,1});
        Call(0x8226d0,{},{p,P("earned")});
        Call(0x822880,{0,P(&rules.empty)},{p,P("earned"),P("test"),1,0});
    }
    void Step(U n) {
        Word(s+0x920)=Tick(n);Word(s+0xb18)=Focus(n);Word(s+0x9e0)=PriorFocus(n);
        vars[1]=Enemy(n);vars[2]=Vectors(n);vars[3]=Visible(n);vars[4]=Graphs(n);
        Word(a+0x1f4)=n%8-2;Word(a+0x308)=Bits(Cap(n));Word(pulse+0x24)=Bits(float(n)+.5f);
        auto key=Target(n);
        for (U j=0;j<3;++j) {
            bp[j][0x650/4]=Bits(Cost(n,j));
            Word(units[j].Obj()+0x31c)=n&(1u<<j) ? 256:0;
            Word(units[j].Obj()+0x1b0)=(n+j)%4 ? a:0;
        }
        Call(0x80b8e0,{0,a},{P(&key),Alliance(n)});
        for (U j=0;j<3;++j) Number(Call(0x4045a0,{0,key,a+0xe0+32*j})&255);
        for (U pos=Word(dirty+4);pos!=dirty;pos=Word(pos+4)) Number(Word(pos-0x60+0x190));
        econ[2]=Bits(1.5f);econ[3]=Bits(Income(n));econ[4]=Bits(.4f);
        Call(0x80e520,{0,a});
        Number(brain.At(0x38)==a);
        Number(Word(a+0x1f4));Number(Word(a+0x140)&255);
        Number(Word(a+0x20c));Number(Word(a+0x210));Number(rules.calls);
        Number(Word(pulse+0x24));Number(Word(pulse+0x44));Number(Word(p+0x28));
        for (auto key:labels) Number(Word(Call(0x64f9a0,{},{p,P(key),0})+0x24));
        for (U j=5;j<8;++j) Number(request[j]);
        auto draw=Word(s+0x9bc);
        Number(draw ? (Word(draw+8)-Word(draw+4))/32+1:0);
        armyconsole32::FreeCanvas(s);
        std::printf("%s",Result(vm).c_str());
    }
    ~Original() {
        for (U j=0;j<6;++j) {
            Call(0x408150,{0,P(tasks[j])});Call(0x408d40,{},{P(stage[j])});
            brain.At(0xdc+j*4)=0;
        }
        for (U j=0;j<3;++j) {
            Call(0x402df0,{0,a+0xe0+32*j});
            Call(0x401eb0,{units[j].Entity()+0x60});
        }
        imap.Reset();
        Call(0x401eb0,{P(request)});Call(0x8a31b0,{0,e});
    }
};
} // namespace armytick

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    Call(0x107dea0);
    return armytick::Run<armytick::Original>(argc,argv);
}
