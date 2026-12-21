#include "cmdr_host.h"
#include "influence_map.h"
#include "../structure_ability_fixture.h"

namespace structureAct {
using namespace platoon32;
struct Driver : cmdr::Original {
    U foe[0x308/4]{0x137c9bc,0,1},armies[3]{0,P(foe),army},bit=2;
    std::uint16_t elevation[129*129]{};
    influence32::Map influence;
    skirmres::Original local;
    cmdlist32::Immediate urgent;
    U abilities[2][0x38/4]{},definitions[2][0x300/4]{};
    explicit Driver(Case s) : cmdr::Original(cmdr::Scenario{4}) {
        heights[0]=P(elevation);heights[1]=heights[2]=129;
        map[4]=map[5]=128;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(army+0x128)=P(&bit);Word(army+0x12c)=P(&bit)+4;
        influence.Init(sim,army);
        influence.ScoresAt(0,1).observed[3]=s.Inner();
        influence.ScoresAt(3,1).observed[3]=s.Outer();
        Point p{8,0,8};
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&p,12);
        Word(actor+0x764)=P(&urgent);urgent.unit=actor;Word(actor+0x854)=P(&dispatch);
        Word(actor+0x5b8)=P(abilities);Word(actor+0x5bc)=P(abilities+2);
        for (int i=0;i<2;++i) {
            auto info=P(abilities[i]),bp=P(definitions[i]);
            Word(info)=0x1361d10;Word(info+4)=bp;
            Word(info+8)=~0u;Word(info+12)=s.Cooldown(i);
            Word(info+16)=s.State(i);Word(info+20)=s.Enabled(i)|(s.Active(i)<<8);
            stats32::Init(At(bp+0x64),s.Ability(i));
            Word(bp+0x18c)=Bits(s.SourceCost());
            Word(bp+0x2b0)=Bits(.5f);Word(bp+0x2b4)=Bits(s.Duration());
        }
        blueprint32::Run(vm,s.Script());
        scripttask32::Attach(vm,actor+8,"actor");
        base[0x44/4]=local.m;
        for (U r:{0,1}) local.Credit(s.Local(r),8,r);
        if (s.HasBase()) platoon.At(0xfc)=P(base);
        platoon.At(0x12c)|=1u<<24;
        Word(root+0x40)=s.Id();
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        const U tables[]{0x13859b8,0x1385a04,0x1385a50,0x1385b8c};
        Check(Word(task)==tables[s.Kind()] && Word(task+0x40)==actor+4);
        Word(task+0x24)=s.Phase();
        Word(actor+0x18c)=s.Dead()?256:0;
    }
    void Tick() {
        Value(platoon.At(0x12c)>>24);
        Value(Call(Word(Word(task)+4),{0,task}));Value(Word(task+0x24));
        Value(wakes);Value(urgent.values.Size());
        for (U i=0;i<urgent.values.Size();++i) {
            U c=urgent.values.At(i);
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"data");
            blueprint32::Run(vm,"result=data.AbilityId");
            std::printf("%s ",blueprint32::Result(vm).c_str());
            Value(Word(c+0x98));Value(Word(c+0x9c));
            Call(0x7f3070,{0,c},{1});
            Check(!urgent.values.At(i));
        }
        blueprint32::Run(vm,"result=tostring(actor.checks)");
        std::printf("checked=%s ",blueprint32::Result(vm).c_str());
        Check(!vm.Top() && !Word(db+12));
    }
    ~Driver() {
        for (auto& bp:definitions) stats32::Take(At(P(bp)+0x64));
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
    }
};
} // namespace structureAct

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=structureAct::Cases<structureAct::Driver>(argc>1?std::atoi(argv[1]):1024);
    porder::Finish();
    return result;
}
