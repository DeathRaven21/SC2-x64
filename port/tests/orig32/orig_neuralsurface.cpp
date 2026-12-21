#include "recon_target_host.h"
#include "../neural_surface_fixture.h"

namespace surfaceOrder {
using namespace platoon32;
struct Driver : reconTarget::Original {
    Trial t;
    U index=0;
    U archetype[0xc0/4]{},items[6]{};
    static U __thiscall Parse(void* catalog,Category* out,const char* text) {
        auto& self=*static_cast<Driver*>(porder::Original::current);
        std::printf("[%s] ",text);
        U mask=self.t.Mask(text,self.index++);
        out->Init();out->helper=P(catalog);
        for (U i=0;i<4;++i) if ((mask>>i)&1) out->Add(33+i);
        return P(out);
    }
    explicit Driver(Trial data) : reconTarget::Original(data.Scene()),t(data) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        blueprint32::Run(vm,airOrder::script);
        scripttask32::Attach(vm,actor+8,"actor");
        Word(actor+0x738)=~0u;
        Word(root+0x40)=t.Type();
        Word(types[0].Obj()+0x260)=Bits(25.f);
        attacker[0x44/4]=slot;
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(t.Range());
        if (t.Engineer()) empty.Add(32);
        if (t.UsePlan()) {
            items[0]=items[4]=t.Type();items[2]=22;
            items[1]=Bits(.25f);items[3]=Bits(1.25f);items[5]=Bits(.875f);
            archetype[0xb4/4]=P(items);archetype[0xb8/4]=archetype[0xbc/4]=P(items+6);
            strategy[0x50/4]=P(archetype);
        }
    }
    void Begin() {
        bool naval=t.Naval();
        Call(naval?0x8fa6e0:0x8f2b40,{},{root});
        task=Word(Word(root+12)+16);
        Check(Word(task)==(naval?0x13877bcu:0x138711cu) && Word(task+0x40)==P(strategy));
        Check(Word(task+(naval?0x10c:0x11c))==P(world.db+6));
        Value(*reinterpret_cast<unsigned char*>(platoon.Obj()+0x12f));
        Value(naval?0:*reinterpret_cast<unsigned char*>(task+0x9b));
        U range=task+(naval?0x98:0x9c);
        Value(Word(range));Value(Word(range+4));Value(Word(task+(naval?0xb8:0xc0)));
        auto squad=platoon.Get(1);
        Check(Word(squad+0x50)-Word(squad+0x4c)==40);
        U filter=task+(naval?0x130:0x140);
        for (U c:{Word(squad+0x4c),filter,filter+40})
            for (int i=1;i<N;++i) Value((Word(Word(c+16))>>i)&1);
        Point p{8,1,8};
        std::memcpy(reinterpret_cast<void*>(task+0x68),&p,12);
        Word(range+4)=Bits(t.Radius());
    }
    U Target() {
        U link=Word(task+(t.Naval()?0xa0:0xa4));
        return link?link-4:0;
    }
    void Describe() { Value(Target()?Word(Target()+0x198):0); }
    void Acquire() {
        static constexpr U land[]{0x8ee3d0,0x8ee4e0,0x8ee5f0,0x8ee5f0,0x8ee7a0,
            0x8ee7a0,0x8eeaa0,0x8eeaa0,0x8eeda0,0x8eefa0,0x8eefa0,0x8ef5a0,0x8ef7a0,0x8ef2a0,0x8ef2a0};
        static constexpr U sea[]{0x8f6d20,0x8f6e60,0x8f6fa0,0x8f6fa0,0x8f7180,
            0x8f7180,0x8f74a0,0x8f74a0,0x8f77c0,0x8f79e0,0x8f79e0,0x8f8020,0x8f8240,0x8f7d00,0x8f7d00};
        U a=t.Action(),code=(t.Naval()?sea:land)[a];
        Value((a<4?Call(code,{task}):Call(code,{0,task}))&255);
        Describe();
    }
    void Issue() {
        static constexpr U land[]{0x8ee440,0x8ee550,0x8ee660,0x8ee700,0x8ee8a0,
            0x8ee9a0,0x8eeba0,0x8eeca0,0x8eeea0,0x8ef0a0,0x8ef1a0,0x8ef6a0,0x8ef8a0,0x8ef3a0,0x8ef4a0};
        static constexpr U sea[]{0x8f6d90,0x8f6ed0,0x8f7010,0x8f70e0,0x8f7280,
            0x8f73a0,0x8f75a0,0x8f76c0,0x8f78c0,0x8f7ae0,0x8f7c00,0x8f8120,0x8f8340,0x8f7e00,0x8f7f20};
        if (Target() && t.Change()) Word(Target()+0x18c)|=256;
        U a=t.Action(),code=(t.Naval()?sea:land)[a];
        if (t.Naval() && a<2) Call(code,{},{task});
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
} // namespace surfaceOrder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=surfaceOrder::Cases<surfaceOrder::Driver>(argc>1?std::atoi(argv[1]):1920);
    porder::Finish();
    return result;
}
