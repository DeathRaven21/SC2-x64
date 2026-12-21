#include "ai_brain_lua.h"
#include "skirm_resource.h"
#include "entity_set.h"
#include "../skirmbase_fixture.h"

namespace skirmbase {
using namespace aibrain32;
struct Manager {
    U pad[0x58/4]{};
    entityset32::Set units;
    U count=0;
    void Add(unit32::Unit& u) {
        U result[2]{};
        Call(0x630920,{P(&units)},{P(result),u.Obj()});
        Check(result[1]&1);
    }
};
static_assert(offsetof(Manager,count)==0x80);
struct Original {
    static inline Original* current;
    U brain[0xf8/4]{},b[0xc4/4]{},bp[0x900/4]{},item[0x68/4]{};
    Sim sim;
    Manager eng,fact;
    unit32::Unit unit;
    category32::Category extract{};
    U u=unit.Obj(),base=P(b);

    static U __thiscall Lookup(void*,const char* key) {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return P(&current->extract);
    }
    Original() {
        current=this;
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        extract.Init();
        extract.helper=P(&sim.rules);
        extract.Add(44);
        brain[0xcc/4]=P(&sim);
        Check(Call(0x91d580,{},{base})==base);
        Check(b[0x78/4]!=0 && !b[0x7c/4] && !b[0x84/4] && !b[0x60/4]);
        b[0x34/4]=P(brain); b[0x38/4]=P(&fact); b[0x3c/4]=P(&eng);
        Word(u+0x19c)=P(bp);
        Word(u+0x198)=128;
        Word(u+0x880)=base;
    }
    ~Original() {
        b[0x38/4]=b[0x3c/4]=0;
        b[0x84/4]=b[0x88/4]=b[0x8c/4]=0;
        Call(0x91d620,{},{base});
        extract.Reset();
        current=nullptr;
    }
    void Prepare(Trial trial) {
        U i=trial.i;
        bp[1]=P(&sim.rules);
        bp[0x5c/4]=(i&4) ? 45:44;
        auto& name=*reinterpret_cast<stats32::Text*>(P(bp)+8);
        name.capacity=15;
        name.size=std::strlen(trial.Name());
        std::memcpy(name.small,trial.Name(),name.size+1);
        bp[0xdc/4]=((i/9)%6)|(((i/19)%7)<<8);
        Word(u+0xb0)=Bits(trial.X());
        Word(u+0xb4)=Bits(-77);
        Word(u+0xb8)=Bits(trial.Z());
        Word(u+0x884)=i&8 ? 0:P(item);
        item[0x5c/4]=i%3;
        U pair[8]{},result=0;
        pair[6]=15;
        pair[5]=std::strlen(trial.Key());
        pair[7]=i%5;
        std::memcpy(pair+1,trial.Key(),pair[5]+1);
        Call(0x9265c0,{base+0x74,0,0,0,P(&result)},{b[0x78/4],P(pair)});
        Check(result && Word(result+0x28)==i%5);
        if (i&1) eng.Add(unit);
        if (i&2) fact.Add(unit);
        b[0x70/4]=Bits(trial.Target());
        b[0x84/4]=P(Points);
        b[0x88/4]=b[0x8c/4]=P(Points+trial.Num());
        b[0x90/4]=trial.Mass();
        b[0x94/4]=(i/17)%3;
        b[0x98/4]=i%4;
        eng.count=i%6;
        b[0x9c/4]=2;
        b[0xb0/4]=i%9==5;
        Call(0x91f460,{U(trial.Limit()),base});
    }
    void Remove() {
        Call(0x91f420,{base},{u});
        Call(0x91f470,{u,base});
    }
    void Destroy() { Call(0x91e380,{},{base,u}); }
    void Dump() {
        Value(Call(0x94dda0,{P(&eng),0,0,0,0,u})&255);
        Value(Call(0x94e780,{u,0,0,0,0,P(&fact)})&255);
        Value(Call(0x94dec0,{u,0,0,0,P(&eng)})&255);
        Value(Call(0x94ea80,{u,0,0,0,P(&fact)})&255);
        Value(Call(0x91db30,{0,base})&255);
        Value(Call(0x91db60,{0,base})&255);
        Value(Call(0x91f290,{0,u,0,0,0,base}));
        Value(b[0x90/4]);Value(b[0x98/4]);Value(b[0x9c/4]);Value(b[0xb0/4]);
        Value(eng.count);Value(item[0x5c/4]);
        Value(Word(u+0x880)==base);Value(Word(u+0x884)==P(item));
    }
};
} // namespace skirmbase

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    return skirmbase::Cases<skirmbase::Original>(argc,argv);
}
