#include "classic_platoon.h"
#include "../airattack_fixture.h"

namespace classic {
struct Air : Original {
    U schedule[0xb0/4]{},contact[0x2d8/4]{},list[4]{},pointer=P(contact);
    static U __thiscall Blips(U) { return P(static_cast<Air*>(Self())->list); }
    explicit Air(Scenario s) : Original(s) {
        Check(Word(task)==0x1384e04);
        Value(Word(task+0x74));
        AirSearch h{t};
        auto v=t.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x48),&v,12);
        Word(task+0x24)=h.Phase();Word(task+0x70)=t.Moving();
        Word(task+0x78)=Bits(t.MergeTime());Word(task+0x7c)=Bits(t.TravelTime());
        Word(task+0x80)=Bits(h.TargetTime());Word(task+0x84)=Bits(h.CarrierTime());
        if (t.Current()) Call(0x630860,{task+0x40,0,0,0,units[2].Obj()});
        visibility[7]=P(reinterpret_cast<void*>(Blips));
        contact[0x2cc/4]=units[2].Obj()+4;
        list[1]=P(&pointer);list[2]=list[3]=P(&pointer+t.Candidate());
        Call(0x93e060,{},{P(schedule)});
        schedule[2]=sim;schedule[0xa4/4]=h.LastTick();Word(sim+0x8f8)=P(schedule);
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) Word(units[2].Obj()+0x18c)|=256;
        auto r=Call(0x8c4880,{0,task});
        Value(r);Value(Word(task+0x24));
        U target=Word(task+0x40);
        Value(target?Word(target-4+0x198):0);
        for (U k=0x48;k<0x60;k+=4) Value(Word(task+k));
        Value(Word(task+0x70)&255);
        for (U k=0x78;k<=0x84;k+=4) Value(Word(task+k));
        Value(schedule[0xa4/4]);Value((schedule[0x9c/4]-schedule[0x98/4])/8);
        TraceCommands();
        Word(sim+0x920)+=r;
        return !CarrierBuild();
    }
    ~Air() { Call(0x93e2c0,{P(schedule)}); }
};
} // namespace classic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);porder::Prepare();spatial32::Prepare();
    int result=classic::Cases<classic::Air>(argc>1?std::atoi(argv[1]):720,4);
    porder::Finish();Call(0x10b6650);
    return result;
}
