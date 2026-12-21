#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "unit_types.h"
#include "command_queue.h"
#include "skirm_resource.h"
#include "statvalues.h"
#include "../skirmfactory_fixture.h"

namespace skirmfactory {
using namespace aibrain32;

struct Original {
    using Category=category32::Category;
    static inline Original* current=nullptr;
    script32::State vm;
    U brain[0xf8/4]{0x1362c30};
    rules32::Rules rules{0x3c};
    Category factory{},empty{};
    buildcheck::Blueprint producer,targets[5];
    unitmap32::DB<1> entities;
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    U army[0x310/4]{0x137c9bc},builder[0x70/4]{0x1364dcc};
    unit32::Unit unit;
    U u=unit.Obj(),sim=P(raw),db=P(commands);
    cmdqueue32::Queue primary{u},alternate{u};
    U wakes=0;
    U rng[627]{},item[0x64/4]{0x138b360},vt[7]{},spec[0xe0/4]{P(vt)};
    U strategy[0xfc/4]{},base[0x48/4]{};
    skirmres::Original central,local;
    struct Entry { stats32::Text text{};int count=0; };
    Entry elements[5][4]{};
    U options[5][4]{};
    std::string trace;
    Case test;
    static void __thiscall Wake(void*) { ++current->wakes; }
    U dispatchVt[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVt);
    static U __thiscall LookupSet(void*,const char* key) {
        return P(std::strcmp(key,"FACTORY") ? &current->empty:&current->factory);
    }
    static U __thiscall LookupUnit(void*,stats32::Text* key) {
        U j=current->test.Id(key->c_str());
        current->trace+=char('a'+j);
        return current->test.Missing() && j==2 ? 0:current->targets[j].Obj();
    }
    static U __thiscall Self(U p) { return p; }
    Category& Allowed() { return *reinterpret_cast<Category*>(P(army)+0x1c0); }
    Category& Restricted() { return *reinterpret_cast<Category*>(u+0x698); }
    Category& Buildable() { return *reinterpret_cast<Category*>(producer.Obj()+0x578); }
    explicit Original(Case c) : test(c) {
        current=this;
        Word(0x18ca52c)=sim;
        Apply(vm);
        blueprint32::Run(vm,"brain={} other={} builder={}");
        brain[0x34/4]=P(army);brain[0xcc/4]=sim;brain[0xd4/4]=P(strategy);
        army[2]=2;army[0x268/4]=sim;army[0x26c/4]=P(&brain);
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Word(sim+0x920)=c.Tick(); Word(sim+0x924)=P(rng);
        Call(0x411510,{c.Seed(),0,P(rng)});
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        rules.vt[15]=P(reinterpret_cast<void*>(LookupUnit));
        for (auto* set:{&factory,&empty,&Allowed(),&Restricted(),&Buildable()}) set->Init();
        factory.Add(32);
        producer.data[0]=0x135aef0;producer.data[0x5c/4]=32;
        Call(0x4fb060,{},{unit.Entity()});
        unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"builder");
        Word(u+0x198)=1;Word(u+0x19c)=producer.Obj();
        Word(u+0x1ac)=sim;Word(u+0x1b0)=P(army);Word(u+0x880)=P(base);
        Word(u+0x738)=~0u;
        Word(u+0x75c)=P(&primary);
        Word(u+0x760)=c.Alternate() ? P(&alternate):0;
        Word(u+0x85c)=c.Builder() ? P(builder):0;
        Word(u+0x84c)=Word(u+0x850)=P(&dispatch);
        entities.nodes[0].key=1;entities.nodes[0].value=unit.Entity();
        strategy[0x7c/4]=central.m;
        base[0x44/4]=local.m;
        for (U j=0;j<c.Types();++j) {
            auto& bp=targets[j];
            bp.data[0]=0x135aef0;bp.data[0x5c/4]=33+j;
            bp.data[0x520/4]=Bits(c.Cost(j,0));bp.data[0x524/4]=Bits(c.Cost(j,1));
            if (c.Allowed(j)) Allowed().Add(33+j);
            if (c.Buildable(j)) Buildable().Add(33+j);
            if (c.Restricted(j)) Restricted().Add(33+j);
        }
        vt[6]=P(reinterpret_cast<void*>(Self));
        stats32::Init(*reinterpret_cast<stats32::Text*>(P(spec)+8),"Produce");
        spec[0x64/4]=c.Announce();spec[0x68/4]=c.Storage();
        for (U r:{0,1}) {
            Word(u+0x690+0x84+r*4)=Bits(c.Scale(r));
            for (auto* m:{&central,&local}) {
                if (c.Storage()<8) m->Add(c.Storage(),r,.31f,-1.f);
                m->Credit(c.Balance(m==&local,r),c.Deposit(),r);
                m->Credit(1.75f,8,r);
            }
        }
        spec[0xd4/4]=P(options);
        spec[0xd8/4]=P(options+c.Choices());
        for (U j=0;j<c.Choices();++j) {
            options[j][1]=P(elements[j]);options[j][2]=P(elements[j]+c.Size(j));
            for (U k=0;k<c.Size(j);++k) {
                auto& entry=elements[j][k];
                stats32::Init(entry.text,c.Name(c.Entry(j,k)));
                entry.count=c.Count(j,k);
            }
        }
        item[1]=P(&brain);item[0x48/4]=P(spec);item[0x60/4]=3;
    }
    ~Original() {
        for (U j=0;j<test.Choices();++j)
            for (U k=0;k<test.Size(j);++k) Call(0x4034a0,{0,P(&elements[j][k])});
        Call(0x7eb9a0,{},{db});
        Call(0x4fb400,{},{unit.Entity()});
        for (auto* set:{&factory,&empty,&Allowed(),&Restricted(),&Buildable()}) set->Reset();
        brain[0xd4/4]=0;
        Word(0x18ca52c)=0;
        current=nullptr;
    }
    bool Can() { return Call(0x948960,{0,P(item)},{u})&255; }
    void Perform() { Call(0x948cb0,{0,P(item)},{u,P(&brain)}); }
    void Lookup() { std::printf("[%s]",trace.c_str());trace.clear(); }
    void Dump() {
        Value(item[0x60/4]);Value(rng[624]);Value(wakes);Value(Word(db+12));
        U pending[16]{},n=0;
        for (auto* q:{&primary,&alternate}) {
            Value(q->values.Size());
            for (U i=0;i<q->values.Size();++i) {
                U c=q->values.At(i);
                Value(Word(c+0x40));Value(Word(c+0x98));Value(Word(Word(c+0x5c)+0x5c));
                Check(n<16);pending[n++]=c;
            }
            Call(0x7fafc0,{},{P(q)});
        }
        Check(n==Word(db+12));
        for (U j=0;j<n;++j) Call(0x7f3070,{0,pending[j]},{1});
        Check(!Word(db+12));
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();bvser32::Redirect();spatial32::Prepare();
    for (unsigned f:{0xb5ec70,0x409980,0x409ab0,0x65b6d0,0x4fbff0,0x7f6240}) Call(f);
    unit32::Register();
    for (unsigned f:{0x1069950,0x1069ef0,0x1066240,0x10662a0,0x10662b0}) Call(f);
    bvser32::Lookup(0x1539c60);
    bvser32::Word(0x193d3cc)=1;
    for (unsigned f:{0x106ca90,0x106cbd0,0x106ce60,0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
                     0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=skirmfactory::Cases<skirmfactory::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return result;
}
