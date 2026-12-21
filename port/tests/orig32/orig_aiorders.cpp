#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "command_queue.h"
#include "sim_unit_map.h"
#include "../aiorders_fixture.h"

namespace aiorders {
using namespace aibrain32;
struct Original {
    script32::State vm;
    Brain self;
    buildcheck::World world;
    buildcheck::Blueprint target,producer;
    rules32::Rules rules{0x3c};
    category32::Category factory{},empty{};
    unitmap32::DB<1> entities;
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    U army[0x310/4]{0x137c9bc},builder[0x70/4]{0x1364dcc};
    unit32::Unit unit;
    U u=unit.Obj(),sim=P(raw),db=P(commands);
    cmdqueue32::Queue primary{u},alternate{u};
    U wakes=0;
    static inline Original* current=nullptr;
    static void __thiscall Wake(void*) { ++current->wakes; }
    U dispatchVt[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVt);
    static U __thiscall LookupSet(void*,const char* name) {
        return P(std::strcmp(name,"FACTORY") ? &current->empty:&current->factory);
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army);
        self.At(0xcc)=sim;
        army[2]=2;
        army[0x268/4]=sim;
        army[0x26c/4]=P(&self);
        float start[]{5,6};
        Call(0x80b6f0,{0,P(army)},{P(start)});
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        factory.Init();empty.Init();factory.Add(32);
        target.vt[5]=producer.vt[5]=0x5a7610;
        target.data[0x5c/4]=33;
        producer.data[0x5c/4]=32;
        world.terrain.map[4]=world.terrain.map[5]=16;
        Call(0x4fb060,{},{unit.Entity()});
        unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"builder");
        Word(u+0x198)=1;Word(u+0x19c)=producer.Obj();
        Word(u+0x1ac)=sim;Word(u+0x1b0)=P(army);
        Word(u+0x738)=~0u;
        Word(u+0x75c)=P(&primary);
        Word(u+0x84c)=Word(u+0x850)=P(&dispatch);
        entities.nodes[0].key=1;entities.nodes[0].value=unit.Entity();
    }
    ~Original() {
        Call(0x7eb9a0,{},{db});
        Call(0x4fb400,{},{unit.Entity()});
        factory.Reset();
        empty.Reset();
        current=nullptr;
    }
    void Command(U c) {
        Show(Word(c+0x40));Show(Word(c+0x98));Show(Word(c+0x5c)==target.Obj());
        for (U j=0;j<4;++j) Show(Word(c+0x48+4*j));
        for (U j=0;j<10;++j) Show(Word(c+0x9c+4*j));
        U begin=Word(c+0xc8),end=Word(c+0xcc);
        Check(end==begin || end==begin+4);
        Show((end-begin)/4);
        if (end!=begin) Show(Word(begin));
    }
    void Step(const Data& q) {
        world.Begin(raw,target,q);
        world.Sync();
        rules.reply=q.found?target.Obj():0;
        rules.finds=0;
        army[0x194/4]=q.full;
        Word(u+0x85c)=q.builder?P(builder):0;
        Word(u+0x18c)=q.dead?256:0;
        Word(u+0x760)=q.alternate?P(&alternate):0;
        producer.data[0x3d0/4]=q.single?256:0;
        wakes=0;
        blueprint32::Run(vm,q.script);
        Show(Call(0x62cd20,{0,0,0,0,0,rules.reply},{P(&self),u})&255);
        Show(Call(0x62ce80,{0,P("direct"),0,0,P(&self)},{u,q.trial%3-1})&255);
        Row(q.trial,Result(vm),rules.finds,rules.lookup,primary.values.Size(),
            alternate.values.Size(),wakes,self.At(0xc8),Word(db+12));
        U map=P(&self)+0xc0,node=0;
        Call(0x6313a0,{P(&node),map});
        Check(self.At(0xc8)==1);
        Show(Word(node+12));Show(Word(node+16));
        Show(Word(node+20)==u+4);Show(Word(node+28)!=0);
        Call(0x635780,{map});
        U pending[8]{},n=0;
        for (auto* queue:{&primary,&alternate}) {
            for (U i=0;i<queue->values.Size();++i) {
                U c=queue->values.At(i);
                Command(c);
                Check(n<8);
                pending[n++]=c;
            }
            Call(0x7fafc0,{},{P(queue)});
        }
        Check(n==Word(db+12));
        for (U j=0;j<n;++j) Call(0x7f3070,{0,pending[j]},{1});
        Check(!Word(db+12));
    }
};
} // namespace aiorders

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    buildcheck::Prepare();
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
                     0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    Call(0x106d0d0);
    Call(0x106d120);
    aibrain32::Describe();
    int rc=aiorders::Cases<aiorders::Original>(argc>1?std::atoi(argv[1]):512);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return rc;
}
