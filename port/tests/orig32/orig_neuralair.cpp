#include "recon_target_host.h"
#include "../neural_air_fixture.h"

namespace airOrder {
using namespace platoon32;
struct Driver : reconTarget::Original {
    TrialData t;
    U count=0;
    U archetype[0xc0/4]{},items[6]{};
    static U __thiscall Parse(void* catalog,category32::Category* out,const char* text) {
        auto& self=*static_cast<Driver*>(porder::Original::current);
        std::printf("[%s] ",text);
        U mask=self.t.OrdinalMask(text,self.count++);
        out->Init();out->helper=P(catalog);
        for (U i=0;i<4;++i) if ((mask>>i)&1) out->Add(33+i);
        return P(out);
    }
    explicit Driver(TrialData data) : reconTarget::Original(data.Scene()),t(data) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        blueprint32::Run(vm,script);
        scripttask32::Attach(vm,actor+8,"actor");
        Word(actor+0x738)=~0u;
        Word(root+0x40)=t.Type();
        if (t.UsePlan()) {
            items[0]=items[4]=t.Type();items[2]=22;
            items[1]=Bits(.25f);items[3]=Bits(1.25f);items[5]=Bits(.875f);
            archetype[0xb4/4]=P(items);archetype[0xb8/4]=archetype[0xbc/4]=P(items+6);
            strategy[0x50/4]=P(archetype);
        }
    }
    void Begin() {
        Call(0x8e9530,{},{root});
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x13868a0 && Word(task+0x40)==P(strategy));
        Check(*reinterpret_cast<unsigned char*>(platoon.Obj()+0x12f)==1);
        Check(Word(task+0x12c)==P(world.db+6));
        std::printf("%s ",At(task+0xc4).c_str());
        for (U offset:{0xe0,0x98,0x9c,0xb8}) Value(Word(task+offset));
        U attack=platoon.Get(1);
        Check(Word(attack+0x50)-Word(attack+0x4c)==40);
        for (U c:{Word(attack+0x4c),task+0x158,task+0x180})
            for (int i=1;i<N;++i) Value((Word(Word(c+16))>>i)&1);
        auto origin=t.Origin();
        std::memcpy(reinterpret_cast<void*>(task+0x68),&origin,12);
        Word(task+0x9c)=Bits(t.Radius());
    }
    U Target() {
        U source=Word(task+0xa0);
        return source?source-4:0;
    }
    void Describe() { Value(Target()?Word(Target()+0x198):0); }
    void Acquire() {
        constexpr U tests[]{0x8e5e60,0x8e5fa0,0x8e60e0,0x8e6220,0x8e6440,0x8e6660,
                            0x8e6880,0x8e6cc0,0x8e7300,0x8e6ee0,0x8e7100,0x8e6aa0};
        U a=t.Action(),code=tests[a];
        Value((a<3?Call(code,{task}):Call(code,{0,task}))&255);
        Describe();
    }
    void Issue() {
        constexpr U orders[]{0x8e5ed0,0x8e6010,0x8e6150,0x8e6320,0x8e6540,0x8e6760,
                             0x8e6980,0x8e6dc0,0x8e7400,0x8e6fe0,0x8e7200,0x8e6ba0};
        if (Target() && t.n%3==1) Word(Target()+0x18c)|=256;
        U a=t.Action(),code=orders[a];
        if (a<2) Call(code,{},{task});
        else Call(code,{0,0,0,0,0,task});
        Describe();
    }
    void Finish() {
        blueprint32::Run(vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",blueprint32::Result(vm).c_str());
        Close();
        Call(0x4fb400,{},{actor+8});
        for (int i=1;i<N;++i) Check(!Word(units[i].Obj()+4));
    }
};
} // namespace airOrder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=airOrder::Cases<airOrder::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    return result;
}
