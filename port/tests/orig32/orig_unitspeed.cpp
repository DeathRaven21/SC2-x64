#include "unit_runtime.h"
#include "../unitspeed_fixture.h"

namespace unitspeed {
using bvser32::Word;
struct Driver {
    unit32::Unit units[5];
    unit32::Entity prop;
    U bp[5][0x800/4]{},u=units[0].Obj(),cargo[5]{};
    U agent[0xf0/4]{},desc[16]{},group[0xb0/4]{},handle=P(group),slots[3][16]{};
    void Begin(const Data& t) {
        for (U j=0;j<5;++j) {
            std::memcpy(bp[j]+0xb0/4,&t.bodies[j],16);
            Word(units[j].Obj()+0x19c)=P(bp[j]);
            cargo[j]=j==2 ? prop.Obj():units[j<2?j+1:j].Entity();
        }
        bp[0][0x334/4]=Bits(t.top);bp[0][0x2d4/4]=U(t.flying)<<16;
        bp[0][0x360/4]=Bits(t.turn);bp[0][0x760/4]=Bits(t.speed);
        Word(u+0x868)=Bits(t.cache);Word(u+0x9ac)=U(t.air)<<24;
        Word(u+0x758)=t.motion ? P(agent):0;
        Word(u+0x864)=t.transport ? P(agent):0;
        Word(u+0x6c8)=Bits(t.factor);
        Word(u+0x768)=t.agent ? P(agent):0;
        Word(u+0x8a0)=Bits(-5);
        Word(u+0x1e8)=P(cargo);Word(u+0x1ec)=P(cargo+t.count);
        agent[2]=P(desc);
        if (t.group) agent[0x44/4]=P(&handle);
        group[2]=3<<16;group[0x84/4]=P(slots);
        slots[t.index][0x2c/4]=Bits(t.scale);
        agent[0x48/4]=t.index;
        desc[3]=Bits(t.steer);desc[8]=Bits(t.rotate);
    }
    void Unload(bool refresh) {
        Word(u+0x1ec)=P(cargo);
        if (refresh) Word(u+0x868)=Bits(-1);
    }
    void Mass() { Show(Bits(float(CallF(0x79ba80,{0,u}))));Show(Word(u+0x868)); }
    void Update() {
        Call(0x79c600,{u});
        Show(Word(u+0x8a0));Show(Word(u+0x868));Show(group[2]>>16);
        for (auto j:{2,4,7,9}) Show(desc[j]);
    }
};
} // namespace unitspeed
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitspeed::Run<unitspeed::Driver>(argc,argv);
}
