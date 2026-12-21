#include "ai_brain_lua.h"
#include "command_queue.h"
#include "entity_set.h"
#include "sim_unit_map.h"
#include "spatial_entities.h"
#include "../aiproduction_fixture.h"

namespace production {
using namespace aibrain32;
using Category=category32::Category;
struct Blueprint {
    U data[0x938/4]{0x135aef0};
    U Obj() const { return P(data); }
    Category& Buildable() { return *reinterpret_cast<Category*>(Obj()+0x578); }
};
struct Original {
    script32::State vm;
    Brain self;
    rules32::Rules rules{0x3c};
    Category factory{},mobile{};
    unitmap32::DB<producers> entities;
    entityset32::Set sets[producers];
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    U army[0x310/4]{0x137c9bc},builders[producers][0x70/4]{};
    unit32::Unit units[producers];
    Blueprint bp[types];
    U sim=P(raw),db=P(commands);
    cmdqueue32::Queue queues[producers][2];
    U wakes=0;
    std::string trace;
    static inline Original* current=nullptr;
    static void __thiscall Wake(void*) { ++current->wakes; }
    U dispatchVt[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVt);
    static U __thiscall LookupSet(void*,const char* name) {
        current->trace+=std::string(name)+",";
        if (!std::strcmp(name,"MOBILE")) return P(&current->mobile);
        Check(!std::strcmp(name,"FACTORY"));
        return P(&current->factory);
    }
    static U __thiscall At(void*,U ordinal) {
        current->trace+=std::to_string(ordinal)+",";
        for (U j=0;j<types;++j) if (ordinal==ordinals[j]) return current->bp[j].Obj();
        return 0;
    }
    static U __thiscall FindBp(void*,stats32::Text* name) {
        std::string key(name->c_str(),name->size);
        current->trace+=key+",";
        for (U j=0;j<types;++j) if (key==names[j]) return current->bp[j].Obj();
        return 0;
    }
    Category& AllowedSet() { return *reinterpret_cast<Category*>(P(army)+0x1c0); }
    Category& Restrictions(U j) { return *reinterpret_cast<Category*>(units[j].Obj()+0x698); }
    void Set(Category& c,U mask) {
        c.Reset();c.Init();c.helper=P(&rules);
        for (U j=0;j<types;++j) if (mask & (1u<<j)) c.Add(ordinals[j]);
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
        army[0x2f4/4]=P(sets);
        army[0x2f8/4]=army[0x2fc/4]=P(sets+producers);
        army[0x300/4]=32;army[0x304/4]=35;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        rules.vt[7]=P(reinterpret_cast<void*>(At));
        rules.vt[15]=P(reinterpret_cast<void*>(FindBp));
        rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        factory.Init();mobile.Init();AllowedSet().Init();
        Set(factory,15);Set(mobile,4);
        for (U j=0;j<types;++j) bp[j].data[0x5c/4]=ordinals[j];
        for (U j=0;j<producers;++j) {
            auto& unit=units[j];
            U u=unit.Obj();
            Call(0x4fb060,{},{unit.Entity()});
            unit32::SetupEntity(unit.Entity(),true);
            scripttask32::Attach(vm,unit.Entity(),Name(j).c_str());
            Word(u+0x198)=j+1;Word(u+0x19c)=bp[j].Obj();
            Word(u+0x1ac)=sim;Word(u+0x1b0)=P(army);
            Word(u+0x738)=~0u;
            Word(u+0x75c)=P(queues[j]);
            Word(u+0x84c)=Word(u+0x850)=P(&dispatch);
            Word(sets[j].end)=unit.Entity();sets[j].end+=4;
            entities.nodes[j].key=j+1;entities.nodes[j].value=unit.Entity();
            builders[j][0]=0x1364dcc;builders[j][1]=u;
            queues[j][0].unit=queues[j][1].unit=u;
            bp[j].Buildable().Init();
            Restrictions(j).Init();
        }
        U expired[13]{};
        Call(0x4fb060,{},{P(expired)});
        scripttask32::Attach(vm,P(expired),"dead");
        Call(0x4fb400,{},{P(expired)});
        for (auto* script:failures) blueprint32::Run(vm,script);
    }
    ~Original() {
        Call(0x7eb9a0,{},{db});
        for (U j=0;j<producers;++j) {
            Restrictions(j).Reset();
            bp[j].Buildable().Reset();
            Call(0x4fb400,{},{units[j].Entity()});
        }
        factory.Reset();mobile.Reset();AllowedSet().Reset();
        current=nullptr;
    }
    void Candidates(U trial) {
        U src[4]{},copy[4]{},first=0,last=0;
        Check(Call(0x632330,{0,P(src)})&255);
        for (U j=0;j<8;++j) {
            U unit=units[(trial+j)%producers].Obj();
            Call(0x632340,{P(&unit),0,0,0,P(src)});
        }
        Check(Call(0x632220,{},{P(copy),P(src)})==P(copy));
        Check(src[1]!=copy[1]);
        // Make room in the original vector and insert at either end or in
        // the middle, preserving the independent copy for comparison.
        src[2]-=4;
        U unit=units[(trial+1)%producers].Obj();
        Call(0x636200,{P(&unit)},{P(src),src[1]+4*(trial%8)});
        for (auto* list:{src,copy}) {
            Call(0x632310,{P(&first),P(list)});
            Call(0x632320,{P(&last),P(list)});
            Check(!(Call(0x632330,{0,P(list)})&255) && last==first+32);
            for (;first!=last;first+=4) Show(Word(Word(first)+0x198));
            Call(list==src ? 0x6322e0:0x6342b0,{0,0,0,0,P(list)});
            Check(!list[1] && !list[2] && !list[3]);
        }
    }
    void Step(U i) {
        wakes=0;
        trace.clear();
        Set(AllowedSet(),Allowed(i));
        for (U j=0;j<producers;++j) {
            U flags=Flags(i,j),u=units[j].Obj();
            Word(u+0x85c)=flags&2?0:P(builders[j]);
            Word(u+0x760)=flags&1?P(&queues[j][1]):0;
            Word(u+0x18c)=(flags&4?1:0)|(flags&8?256:0);
            Word(u+0x1a8)=flags&16?256:0;
            bp[j].data[0x3d0/4]=flags&32?256:0;
            Set(bp[j].Buildable(),Buildable(i,j));
            Set(Restrictions(j),Restricted(i,j));
        }
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s %s ",i,Result(vm).c_str(),trace.c_str());
        Candidates(i);
        Show(wakes);Show(Word(db+12));
        for (auto& pair:queues) for (auto& q:pair) {
            Show(q.values.Size());
            for (U j=0;j<q.values.Size();++j) {
                U c=q.values.At(j);
                Check(Word(c+0x98)==9);
                Show(Word(c+0x40));Show(Word(Word(c+0x5c)+0x5c));
            }
            Call(0x7fafc0,{},{P(&q)});
        }
        while (Word(db+12)) {
            U node=Word(Word(db+8)),id=Word(node+12);
            U c=Call(0x7ebdc0,{0,0,0,0,db},{id});
            Check(c && c==Word(node+16));
            Show(id);Show(Word(Word(c+0x5c)+0x5c));
            Call(0x7f3070,{0,c},{1});
        }
        std::puts("");
    }
};
} // namespace production
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    spatial32::Prepare();
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
                     0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    aibrain32::Bind(0x106d100,0x106d120);
    aibrain32::Describe();
    int rc=production::Cases<production::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return rc;
}
