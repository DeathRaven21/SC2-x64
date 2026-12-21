#include "classic_platoon.h"
#include "../transportattack_fixture.h"

namespace classic {
struct TransportAttack : Original {
    U stats[11]{},other[0x320/4]{},list[3]{army,P(foe),P(other)};
    explicit TransportAttack(Scenario s) : Original(s) {
        Check(Word(task)==0x1387adc);
        Value(Word(task+0x50));
        LiftSearch h{t};
        auto v=h.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x44),&v,12);
        Word(task+0x24)=h.Phase();Word(task+0x40)=t.Moving();
        if (t.Failed()) Word(task+0x3c)=2;
        brain[0x38/4]=h.Enemy()?P(foe):0;
        foe[0x1ec/4]=Bits(h.EnemyStart().x);foe[0x1f0/4]=Bits(h.EnemyStart().z);
        other[2]=3;other[0x1e8/4]=t.Row()%5==0;
        other[0x1ec/4]=Bits(77.f);other[0x1f0/4]=Bits(36.f);
        Word(sim+0x938)=P(list);Word(sim+0x93c)=Word(sim+0x940)=P(list+3);
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
        owner[0x2b4/4]=P(stats);
        carriers.helper=P(&rules);
        if (h.HasStat()) {
            U m=Call(0x64fac0,{},{P(stats),P("Units_Active")})+0xa8;
            U pair[]{types[4].Obj(),Bits(h.Count())},entry=0;
            Call(0x826b20,{m,0,0,0,P(&entry)},{Word(m+4),P(pair)});
            Check(Word(entry+12)==pair[0]);
        }
    }
    bool Step(int) {
        auto r=Call(0x902310,{0,task});
        Value(r);Value(Word(task+0x24));Value(Word(task+0x3c));Value(Word(task+0x40)&255);
        for (U p=0x44;p<0x50;p+=4) Value(Word(task+p));
        Value(rng[624]);
        TraceCommands();
        return !Lift();
    }
    ~TransportAttack() {
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});Call(0x80aed0,{0,0,0,0,P(stats)});
    }
};
} // namespace classic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);porder::Prepare();spatial32::Prepare();
    int result=classic::Cases<classic::TransportAttack>(argc>1?std::atoi(argv[1]):576,6);
    porder::Finish();Call(0x10b6650);
    return result;
}
