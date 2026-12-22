#include "platoon_order_host.h"
#include "../platoon_combat_fixture.h"

namespace combatorder {
struct Driver : Original {
    U navigation[0x48/4]{};
    U enemy[0x308/4]{0x137c9bc};
    explicit Driver(Scenario s) : Original(s.Seed()) {
        for (int i=0;i<s.Size();++i) {
            auto u=units[i].Obj();
            Word(u+0x18c)=s.Dead(i)?256:0;
            Word(u+0x358)=2;Word(u+0x768)=P(navigation);
            Word(u+0x738)=s.Allows(i)?~0u:0;
            Word(u+0x72c)=Word(u+0x730)=Bits(s.Range(i));
            Call(0x8421d0,{0,0,0,0,0,s.Squad(i)},{platoon.Obj(),u});
        }
        Word(units[N-1].Obj()+0x1b0)=P(enemy);
    }
    void Issue(int op,Point& goal,Scenario s) {
        cmdlist32::Vector result{};
        const U out=P(&result),kind=s.Kind(),p=platoon.Obj(),target=units[N-1].Entity();
        switch (op) {
        case 0: Call(0x843d80,{0,P(&goal)},{p}); break;
        case 1: Check(Call(0x843f90,{0,P(&goal),p},{out})==out); break;
        case 2: Check(Call(0x845710,{},{p,out,target,s.Clear(),kind})==out); break;
        case 3: Check(Call(0x8456e0,{kind,target,0,0,out},{p})==out); break;
        case 4: Check(Call(0x848bc0,{},{p,out,P(&goal),kind})==out); break;
        case 5: Check(Call(0x848da0,{},{p,out,P(&goal)})==out); break;
        case 7: Check(Call(0x844a40,{},{p,out,target,s.Clear(),kind})==out); break;
        case 8: Check(Call(0x8461d0,{},{p,out,units[N-1].Obj(),kind})==out); break;
        case 9: Check(Call(0x8464b0,{},{p,out,Bits(goal.x),Bits(goal.y),Bits(goal.z),kind})==out); break;
        case 6:
            Word(p+0x12c)|=0x10000;
            Call(0x843b80,{},{p,kind});
            Value((Word(p+0x12c)>>16)&255);
            for (auto& actor:units) Value(Word(actor.Obj()+0x888)==p);
            break;
        }
        Value(result.Size());
        for (U i=0;i<result.Size();++i) Value(Word(result.At(i)+0x40));
        for (auto& q:queues) Value(q.type);
        if (op && op!=6) Call(0x65a090,{0,0,0,0,out});
    }
};
} // namespace combatorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=combatorder::Cases<combatorder::Driver>(argc>1?std::atoi(argv[1]):1792);
    porder::Finish();
    return result;
}
