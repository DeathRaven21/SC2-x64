#include "ai_brain_lua.h"
#include "statvalues.h"
#include "../armytrigger_fixture.h"

namespace armytrigger {
using namespace aibrain32;
static U* mutex;
static unsigned waits,signals,closed;
static U __stdcall Event(U a,U b,U c,U d) {
    Check(!(a|b|c|d));
    return 71;
}
static U __stdcall Wait(U event,U ms) {
    Check(event==71 && ms==0xffffffff && mutex[0]==0x80000001 && mutex[1]==71);
    ++waits;
    return WAIT_FAILED;
}
static U __stdcall Signal(U event) { Check(event==71); ++signals; return 1; }
static U __stdcall Close(U event) { Check(event==71); ++closed; return 1; }

struct Original {
    script32::State vm;
    Sim sim;
    Brain self,other;
    Army army{self,sim};
    U p=P(army.stats.data);
    Blueprint bp[4]{};
    category32::Category category{};
    Original() {
        Apply(vm);
        Execute(init);
        self.Attach(vm,"brain");
        other.Attach(vm,"other");
        PutCategory(vm,sim.rules,"even",{7,79});
        PutCategory(vm,sim.rules,"odd",{33,230});
        category.Init();
        category.helper=P(&sim.rules);
        for (U j=0;j<4;++j) {
            bp[j].ordinal=int(ordinals[j]);
            stats32::Init(bp[j].id,names[j]);
            if (j%2) category.Add(ordinals[j]);
        }
        Call(0x822880,{0,P(&category)},{p,P("absent"),P("Index"),1,0});
        U list[3]{};
        Check(Call(0x811980,{0,0,0,0,P(list)})==P(list));
        Check(Word(list[1])==list[1] && !list[2]);
        Call(0x8119a0,{0,0,0,0,P(list)});
        Check(!list[1]);
        U trigger=Call(0xefe00e,{},{0xa0});
        Check(Call(0x821d60,{0,0,0,0,trigger})==trigger);
        Call(0x82bde0,{trigger});
        struct alignas(8) { U item,op; category32::Category c; float threshold; } sample{};
        sample.c.Init();
        for (U ordinal:ordinals) sample.c.Add(ordinal);
        Check(sample.c.begin!=sample.c.original);
        Call(0x8229f0,{0,0,0,0,P(&sample)});
        Check(sample.c.begin==sample.c.original && sample.c.begin==sample.c.end);
        Call(0x8229f0,{0,0,0,0,P(&sample)});
        U control[4]{0x137e4e4,1,1,0};
        Call(0x82bc60,{P(control)});
        Check(control[0]==0x133fcbc);
    }
    ~Original() {
        category.Reset();
        for (auto& b:bp) Call(0x4034a0,{0,P(&b.id)});
    }
    void Execute(const std::string& s) { blueprint32::Run(vm,s); }
    void Prepare(float f,const char* text) {
        auto* n=reinterpret_cast<stats32::Node*>(Call(0x64fbe0,{0,p},{P("Text")}));
        n->mType=3;
        stats32::SetText(*n,text);
        Call(0x64e0f0,{0,p,0,0,0,P(&f)},{P("Rating")});
    }
    void Add(U j,float v) { Call(0x8223b0,{0,p},{P("Units_Active"),P(bp+j),floats::Bits(v)}); }
    void Query() {
        for (auto name:{"Units_Active","Absent"})
            floats::Print(CallSSE(0x822610,{0,p},{P(name),P(&category)}));
    }
    void Snapshot() {
        U head=Word(p+0x24),count=0;
        for (U node=Word(head);node!=head;node=Word(node)) {
            U object=Word(node+8),ref=Word(node+12);
            auto* name=reinterpret_cast<stats32::Text*>(object)->c_str();
            U found[2]{},copy[2]{};
            Check(Call(0x822640,{0,0,0,0,0,P(found)},{p,P(name)})==P(found));
            Check(found[0]==object && found[1]==ref && Word(ref+4)==2);
            Check(Call(0x8226b0,{P(copy),P(found)})==P(copy));
            Check(copy[0]==object && copy[1]==ref && Word(ref+4)==3);
            Call(0x818c40,{P(copy)});
            Call(0x818c40,{P(found)});
            Check(Word(ref+4)==1);
            Check(Call(0x82bc30,{0,ref},{0x153fab0})==0);
            auto* v=reinterpret_cast<U*>(object+0x20);
            std::printf("[%s %u %u",name,(v[1]-v[0])/56,(v[2]-v[0])/56);
            for (U i=v[0];i<v[1];i+=56) {
                std::printf(" %u:%08x:%u",Word(i+4),Word(i+0x30),Word(i+8)!=0);
                if (Word(i+8)) Check(Word(i+8)==P(&sim.rules));
            }
            std::printf("]");
            ++count;
        }
        Check(count==Word(p+0x28));
    }
    void Poll() { Call(0x822a80,{},{p}); Check(!vm.Top()); }
    void Finish() {
        Check(!Word(p+0x28));
        std::puts(Result(vm).c_str());
    }
    void Removal() {
        // The two guards in 0x817630 and 0x64f9a0 acquire the same
        // nonrecursive mutex. Simulate a failed infinite wait on a
        // separate tree so both cleanup paths can run without blocking.
        SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        SetImport(0x10c55b8,reinterpret_cast<void*>(Event));
        SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
        {
            Stats temp(self);
            U q=P(temp.data);
            mutex=temp.data+2;
            auto find=[=](const char* key){ return Call(0x8223f0,{},{q,P(key)}); };
            for (auto key:{"Units_Active","OtherUnits","Unrelated"})
                Call(0x64fbe0,{0,q},{P(key)});
            auto* item=reinterpret_cast<stats32::Node*>(find("OtherUnits"));
            stats32::SetMode(*item,1);
            Call(0x822510,{0,q},{P("Units")});
            Check(waits==1 && signals==1 && mutex[0]==0xc0000000);
            mutex[0]=0;
            Check(temp.data[7]==1 && !find("Units_Active"));
            Check(find("OtherUnits")==P(item) && !item->mMode);
        }
        Check(closed==1);
    }
};
} // namespace armytrigger
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    stats32::PrepareValues(true);
    Call(0x107dea0);
    aibrain32::Bind(0x106cf70,0x106cfb0);
    aibrain32::Bind(0x106cfe0,0x106d000);
    aibrain32::Describe();
    return armytrigger::Run<armytrigger::Original>(argc,argv);
}
