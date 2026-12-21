#include "classic_platoon.h"

namespace classic {
struct Land : Original {
    explicit Land(Scenario s) : Original(s) {
        Check(Word(task)==0x1385c18);
        Value(Word(task+0x7c));
        auto point=t.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x40),&point,12);
        Word(task+0x24)=t.Phase();Word(task+0x78)=t.Moving();
        Word(task+0x88)=Bits(t.TravelTime());Word(task+0x8c)=Bits(t.MergeTime());Word(task+0x90)=Bits(t.TargetTime());
        if (t.Current()) Call(0x630860,{task+0x80,0,0,0,units[2].Obj()});
        if (t.Failed()) Word(task+0x3c)=2;
        if (t.Phase()==1) {
            auto bend=attackPath::middle;
            Call(0x691600,{task+0x68},{P(&bend)});Call(0x691600,{task+0x68},{P(&point)});
        }
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) Word(units[2].Obj()+0x18c)|=256;
        int r=Call(0x8deab0,{0,task});
        Value(r);Value(Word(task+0x24));Value(Word(task+0x3c));
        for (U k=0x40;k<0x58;k+=4) Value(Word(task+k));
        Value(Word(task+0x78)&255);Value(Word(task+0x88));Value(Word(task+0x8c));Value(Word(task+0x90));
        U target=Word(task+0x80);
        Value(target?Word(target-4+0x198):0);
        Value((Word(task+0x70)-Word(task+0x6c))/12);
        for (U p=Word(task+0x6c);p<Word(task+0x70);p+=4) Value(Word(p));
        TraceCommands();
        return r>=0 && !Lift();
    }
};
} // namespace classic
int main(int argc,char** argv) {
    using namespace classic;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);
    porder::Prepare();
    spatial32::Prepare();
    {
        U blank[0x94/4]{};
        Check(Call(0x8de430,{},{P(blank)})==P(blank));
        Check(blank[0]==0x1385c18 && !blank[3] && !blank[0x80/4] && !blank[0x6c/4]);
        blank[0x24/4]=7;blank[0x3c/4]=2;blank[0x78/4]=1;
        blank[0x88/4]=Bits(1.5f);blank[0x8c/4]=Bits(7.f);blank[0x90/4]=Bits(2.5f);
        Call(0x8dea90,{P(blank)});
        Check(!blank[0x24/4] && !blank[0x3c/4] && !blank[0x78/4] && !blank[0x88/4] &&
              blank[0x8c/4]==Bits(7.f) && blank[0x90/4]==Bits(2.5f));
        Call(0x8de5c0,{0,P(blank)},{0});
    }
    int result=classic::Cases<classic::Land>(argc>1?std::atoi(argv[1]):540,2);
    porder::Finish();
    Call(0x10b6650);
    return result;
}
