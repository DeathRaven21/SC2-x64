#include "cmdr_host.h"
#include "../carrierbuild_fixture.h"
#include <new>

namespace carrier {
using namespace platoon32;
struct Original : cmdr::Original {
    Case test;
    U owner[0x320/4]{};
    U slots[31]{},transport=P(slots),actions[5]{};
    unit32::Unit cargo[9];
    int count=0;
    static Original* Self() { return static_cast<Original*>(current); }
    static U __thiscall Stored(void*,UnitSet* out) {
        new (out) UnitSet;
        auto* self=Self();
        U result[2]{};
        for (int i=0;i<self->count;++i) Call(0x630920,{P(out)},{P(result),self->cargo[i].Obj()});
        return P(out);
    }
    static bool __thiscall Eligible(void*,U unit) {
        Check(Self()->actor==unit);
        Value(100);
        return Self()->test.Eligible();
    }
    static void __thiscall ApplyJob(void* me,U unit,U source) {
        Check(Self()->actor==unit && P(Self()->brain)==source && Word(unit+0x884)==P(me));
        Value(200);
    }
    explicit Original(Case value) : cmdr::Original({4}),test(value) {
        blueprint32::Run(vm,init);
        std::memcpy(owner,world.army,sizeof(world.army));
        owner[0x2c4/4]=P(world.list);
        army=P(owner);owner[2]=0;owner[0x308/4]=Bits(100);
        brain[0x34/4]=army;platoon.At(0x128)=army;
        for (int i=0;i<N;++i) {
            Word(units[i].Obj()+0x1b0)=army;
            Word(types[i].Obj()+0x650)=Bits(i?0:test.Cost());
        }
        slots[30]=P(reinterpret_cast<void*>(Stored));
        Word(actor+0x864)=P(&transport);Word(actor+0x760)=P(queues);
        Word(actor+0x94)=Bits(test.Hp());Word(actor+0x98)=Bits(100);
        Word(actor+0x18c)=test.Dead()?256:0;Word(actor+0x318)=test.Building()?32:0;
        Word(actor+0x880)=test.Base()?P(base):0;Word(actor+0x884)=test.Busy()?P(item):0;
        Word(actor+0x738)=test.Allowed()?~0u:0;
        base[0x38/4]=P(manager);
        actions[2]=P(reinterpret_cast<void*>(Eligible));
        actions[4]=P(reinterpret_cast<void*>(ApplyJob));
        item[0]=P(actions);
        for (int i=0;i<9;++i) {
            auto unit=cargo[i].Obj();
            Word(unit+0x198)=40+i;Word(unit+0x19c)=types[1].Obj();
            Word(unit+0x1ac)=sim;Word(unit+0x1b0)=army;
        }
        Call(0x8c6e70,{0,0,0,0,0,actor},{root});
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x1384ee0);
    }
    bool Step(int tick) {
        auto position=test.At(tick);
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&position,12);
        count=test.Stored(tick);
        if (tick && test.Kill()) Word(actor+0x18c)=256;
        if (tick && test.Expire()) {
            U link=Word(actor+4);
            while (link) {
                U next=Word(link+4);
                Word(link)=Word(link+4)=0;
                link=next;
            }
            Word(actor+4)=0;
        }
        auto result=Call(0x8c6a70,{0,task});
        Value(result);Value(Word(task+0x24));Value((Word(task+0x54)-Word(task+0x50))/4);
        Value(Word(task+0x40)==actor+4);
        Trace();
        return int(result)>=0;
    }
    void Finish() {
        U size=(owner[0x2c4/4]-P(world.list))/4;
        Value(size);
        if (size) {
            U group=world.list[0];
            U assigned=Call(0x842550,{0,group,0,0,1});
            Check(assigned && size==1);
            Value(Word(Word(group+0x100)+0x40));
            Value((Word(assigned+12)-Word(assigned+8))/4);
            for (auto& unit:cargo) Value(Word(unit.Obj()+0x888)==group);
            platoon32::Assign(group+0xa0,"Send");
            Call(0x80f0a0,{0,army},{P("Send")});
            Check(owner[0x2c4/4]==P(world.list));
        }
        Close();
    }
};
} // namespace carrier
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    Call(0x107eb90);
    if (Call(0x84a9a0)!=0x1577dcc) return 3;
    Call(0x107ed30);
    int result=carrier::Run<carrier::Original>(argc,argv);
    porder::Finish();
    return result;
}
