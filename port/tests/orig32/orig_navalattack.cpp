#include "classic_platoon.h"
#include "../navalattack_fixture.h"

namespace classic {
struct Naval : Original {
    explicit Naval(Scenario s) : Original(s) {
        Check(Word(task)==0x1385d54);
        Value(Word(task+0x6c));Value(Word(task+0x74));
        SeaSearch h{t};
        Point points[]{h.Goal(),h.Previous()};
        std::memcpy(reinterpret_cast<void*>(task+0x40),points,24);
        Word(task+0x24)=h.Phase();Word(task+0x68)=h.Moving();
        Word(task+0x70)=Bits(h.CarrierTime());
    }
    bool Step(int j) {
        if (j==1 && t.Killed()) Word(units[2].Obj()+0x18c)|=256;
        auto r=Call(0x8e2270,{0,task});
        Value(r);Value(Word(task+0x24));
        for (U k=0x40;k<0x58;k+=4) Value(Word(task+k));
        Value(Word(task+0x68)&255);Value(Word(task+0x70));
        TraceCommands();
        return !CarrierBuild();
    }
};
} // namespace classic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);porder::Prepare();spatial32::Prepare();
    int result=classic::Cases<classic::Naval>(argc>1?std::atoi(argv[1]):720,5);
    porder::Finish();Call(0x10b6650);
    return result;
}
