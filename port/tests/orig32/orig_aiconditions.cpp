#include "ai_brain_lua.h"
#include "../aiconditions_fixture.h"

namespace aiconditions {
using namespace aibrain32;
struct Original {
    static inline Original* current;
    Trial t;
    U tick=0;
    script32::State vm;
    Sim sim;
    Brain first,second;
    U stage[5]{},utility[0xb0/4]{};
    U item[Count][0x118/4]{},entries[Count]{},cached[Count]{},queries[4]{};
    U vt[8]{},army[2][2]{},list[4]{};
    static U __thiscall GetBrain(U* self) { return self[1]; }
    static bool __stdcall Probe(U entry,U brain,U unit) {
        auto& f=*current;
        bool second=brain==P(&f.second);
        Check(!unit && (second || brain==P(&f.first)));
        U j=(entry-P(f.item))/0x118;
        Check(j<Count && entry==P(f.item[j]));
        bool value=f.t.Probe(j,second,f.tick);
        Word(entry+0xec)=value;
        return value;
    }
    void SetUp(Brain& brain,const char* name) {
        brain.Attach(vm,name);
        brain.At(0xec)=P(stage);brain.At(0xcc)=P(&sim);
        blueprint32::Run(vm,std::string("start(")+name+")");
        U a=brain.At(0xd0);
        Check(a && Word(a)==0x1388a54 && Word(a+0x18)==P(&brain));
        Check(Word(a+12) && !(Word(a+0x14)&255));
        Check(Word(a+0x4c)==50 && !Word(a+0x50));
        Word(a+0x20)=P(entries);Word(a+0x24)=P(entries+Count);
        Word(a+0x30)=P(cached);Word(a+0x34)=P(cached+(&brain==&first ? t.Size():0));
        Word(a+0x40)=P(queries);Word(a+0x44)=P(queries+t.QueryCount());
        Word(a+0x4c)=t.Period();Word(a+0x50)=t.First();Word(a+0x54)=t.i%7;
    }
    explicit Original(Trial trial) : t(trial) {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,script);
        Call(0x408d00,{P(stage)});
        for (U j=0;j<Count;++j) {
            item[j][0xe8/4]=t.Type(j);
            entries[j]=P(item[j]);cached[j]=Count-1-j;
        }
        queries[0]=4;queries[1]=7;queries[2]=20;queries[3]=3;
        SetUp(first,"brain");
        if (t.Second()) SetUp(second,"other");
        vt[7]=P(reinterpret_cast<void*>(GetBrain));
        for (U j=0;j<2;++j) {
            army[j][0]=P(vt);
            army[j][1]=j ? P(&second):P(&first);
        }
        for (U j=0;j<4;++j) list[j]=P(army[(t.i%6==1 || j!=1) ? 1:0]);
        sim.data[0x938/4]=P(list);sim.data[0x93c/4]=P(list+t.Armies());
        utility[2]=P(&sim);utility[0x3c/4]=t.i%9;
        Value(taskcounts32::Count(0x409980));Value(taskcounts32::Count(0x409ab0));
    }
    void Step(U i) {
        tick=i;
        Call(0x408ec0,{0,P(stage)});
        utility[3]=i%4!=2;
        Call(0x93e4d0,{0,0,0,0,0,P(utility)});
        Value(Word(first.At(0xd0)+0x50));Value(Word(first.At(0xd0)+0x54));
        if (t.Second()) Value(Word(second.At(0xd0)+0x54));
        Value(utility[0x3c/4]);
    }
    void Finish() {
        if (t.i%2) Call(0x408db0,{0,0,0,0,P(stage)});
        for (auto* brain:{&first,&second}) {
            auto p=brain->At(0xd0);
            if (!p) continue;
            for (U d:{0x20,0x30,0x40}) Word(p+d)=Word(p+d+4)=0;
            brain->At(0xd0)=0;
            Call(0x927960,{0,p},{1});
            brain->At(0xec)=0;
        }
        Call(0x408d40,{},{P(stage)});
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0));
        current=nullptr;
    }
};
} // namespace aiconditions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    {
        std::uint32_t empty[0x58/4]{};
        blueprint32::Check(Call(0x9278e0,{},{P(empty)})==P(empty));
        blueprint32::Check(empty[0]==0x1388a54 && empty[0x4c/4]==50 && !empty[0x50/4]);
        blueprint32::Check(!empty[3] && !empty[8] && !empty[12] && !empty[16]);
        Call(0x927960,{0,P(empty)},{0});
    }
    Call(0x106d350);
    aibrain32::Describe();
    HookJump(0x928c50,reinterpret_cast<void*>(aiconditions::Original::Probe));
    for (int i=-2;i<71;++i) aiconditions::Value(Call(0x928310,{unsigned(i)})&255);
    return aiconditions::Cases<aiconditions::Original>(argc,argv);
}
