#include "platoon_action_lua.h"
#include "../platoonactionlua_fixture.h"

namespace platoonactions {
struct Driver : porder::Original {
    U navigation[0x48/4]{};
    U enemy[0x308/4]{0x137c9bc};
    platoonactions32::Script script{*this};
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
        for (auto& q:queues) q.dirty=false;
    }
    void Trace() {
        for (auto& q:queues) { Value(q.type);Value(q.dirty); }
        for (auto& actor:units) Value(Word(actor.Obj()+0x888)==platoon.Obj());
    }
};
} // namespace platoonactions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonactions32::Prepare({0x107ef80,0x107ef90,0x107efa0,0x107efb0,0x107efc0,0x107efd0,
                               0x107efe0,0x107eff0,0x107f000,0x107f010,0x107f020,0x107f030});
    int result=platoonactions::Cases<platoonactions::Driver>(argc,argv);
    porder::Finish();
    return result;
}
