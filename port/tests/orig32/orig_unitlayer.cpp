#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "../unitlayer_fixture.h"

namespace unitlayer {
using bvser32::Word;
struct Original {
    aibrain32::Sim sim;
    buildcheck::World world;
    buildcheck::Blueprint bp;
    unit32::Unit unit;
    U u=unit.Obj(),army[0x200/4]{},motion[0x100/4]{},queries=0,bits=0;
    category32::Category category[2]{};
    static inline Original* current=nullptr;
    static U __thiscall LookupSet(void*,const char* name) {
        U bit=Category(name);
        auto& self=*current;
        self.queries=self.queries*5+1+bit;
        return P(self.category+((self.bits>>bit)&1));
    }
    Original() {
        current=this;
        sim.rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        for (auto& c:category) { c.Init();c.helper=P(&sim.rules); }
        category[1].Add(37);
        Word(u+0x1ac)=P(&sim);
        Word(u+0x19c)=bp.Obj();
        bp.data[0x5c/4]=37;
    }
    ~Original() { for (auto& c:category) c.Reset(); }
    void Start(const Trial& b) {
        world.Begin(sim.data,bp,b);
        std::memcpy(bp.data+0xec/4,&b.alternate,16);
        bits=b.categories;queries=0;
        Word(u+0x1b0)=b.army ? P(army):0;
        *reinterpret_cast<unsigned char*>(P(army)+0x195)=b.army==2;
        *reinterpret_cast<unsigned char*>(u+0x18f)=b.alt;
        motion[0x54/4]=Bits(b.height);
        Word(u+0x758)=b.mobileUnit?P(motion):0;
    }
    U Resolve(const Vector3& pos,U prior) { return Call(0x701370,{0,unit.Entity()},{P(&pos),prior}); }
};
} // namespace unitlayer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();buildcheck::Prepare();
    Call(0x1074bb0);
    return unitlayer::Run<unitlayer::Original>(argc,argv);
}
