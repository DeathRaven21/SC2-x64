#include "classic_platoon.h"
#include "../platoonhunt_fixture.h"

namespace classic {
struct Hunt final : Original {
    U flags[3][13]{},blip[0x780/4]{0x136715c};
    U extra[7][0x320/4]{},armies[9]{};
    static U __thiscall Resolve(U,U) { return P(static_cast<Hunt*>(Self())->blip); }
    explicit Hunt(Scenario s) : Original(s) {
        Check(Word(task)==(t.Sea()?0x1385b14:0x1385ac8));
        Search h{t};
        Value(Word(task+0x50));
        auto point=h.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x44),&point,12);
        Word(task+0x24)=h.Phase();Word(task+0x40)=h.Moving();
        brain[0x38/4]=P(foe);
        foe[0x1ec/4]=Bits(h.Enemy().x);foe[0x1f0/4]=Bits(h.Enemy().z);
        armies[0]=army;armies[1]=P(foe);
        for (U j=0;j<h.Count();++j) {
            auto v=h.Candidate(j);
            extra[j][2]=j+3;extra[j][0x1e8/4]=h.Out(j);
            extra[j][0x1ec/4]=Bits(v.x);extra[j][0x1f0/4]=Bits(v.z);
            armies[j+2]=P(extra[j]);
            utility.Put(4,v.x,v.y,v.z,"Naval");
        }
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+h.Count()+2);
        auto contact=h.Contact();
        blip[0x190/4]=0x70000038;
        blip[0x1a4/4]=sim;
        std::memcpy(blip+0xa8/4,&contact,12);
        flags[2][1]=h.Hidden()?64:0;
        blip[0x75c/4]=P(flags);
        visibility[19]=P(reinterpret_cast<void*>(Resolve));
    }
    void Step() {
        Value(Call(t.Sea()?0x8dc1b0:0x8db860,{0,task}));
        Value(Word(task+0x24));Value(Word(task+0x40)&255);
        for (U i=0x44;i<0x50;i+=4) Value(Word(task+i));
        Value(rng[624]);
        TraceCommands();
    }
};
} // namespace classic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);porder::Prepare();spatial32::Prepare();
    int result=classic::Hunts<classic::Hunt>(argc>1?std::atoi(argv[1]):1152);
    porder::Finish();Call(0x10b6650);
    return result;
}
