#include "skirm_demand.h"
#include "ai_brain_lua.h"
#include "skirmish_types.h"
#include "catalog_tree.h"
#include "statvalues.h"
#include "../aicondfactory_fixture.h"

namespace aicondfactory {
using skirmres::Bits;
struct Faction {
    struct Entry {
        Entry *left,*parent,*right;
        stats32::Text key,value;
        unsigned char color,nil;
    };
    static_assert(sizeof(Entry)==0x48);
    Entry root{},head{};
    void Init(U* map,const char* name) {
        head.left=head.parent=head.right=&root;
        head.color=head.nil=1;
        root.left=root.parent=root.right=&head;
        root.color=1;
        stats32::Init(root.key,"factory");
        stats32::Init(root.value,name);
        map[1]=P(&head);map[2]=1;
    }
    ~Faction() { stats32::Take(root.key);stats32::Take(root.value); }
};
struct Original : demand::Original {
    script32::State vm;
    aibrain32::Brain brain;
    skirmres::Original local;
    rulecatalog::Tree bases,templates;
    U strategy[0xfc/4]{},base[0xb8/4]{},construction[13]{},maps[3][3]{};
    Faction faction[3];
    U methods[6]{},item[0x158/4]{P(methods)},installed[4][8]{};
    alignas(8) U status[0x118/4]{};
    static U __thiscall AsEngineer(U* self) { return self[1] ? P(self):0; }
    static U __thiscall Lookup(void* self,stats32::Text* name) {
        auto* d=static_cast<Original*>(current);
        if (!std::strcmp(name->c_str(),d->factoryId)) {
            d->trace+=std::string(name->c_str())+",";
            return P(d->factory);
        }
        return Find(self,name);
    }
    const char* factoryId=nullptr;
    static stats32::Text& TextAt(U* p) { return *reinterpret_cast<stats32::Text*>(p); }
    skirmish32::Condition& Spec() { return *reinterpret_cast<skirmish32::Condition*>(status+2); }
    explicit Original(Sample s) : demand::Original(demand::Trial{s.n}) {
        sim[0x8dc/4]=P(vm.wrapper);
        sim[0x8f0/4]=P(construction);
        army[0x190/4]=s.Faction();
        brain.At(0x34)=P(army);brain.At(0xcc)=P(sim);brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        strategy[0x7c/4]=m;
        base[0x44/4]=local.m;
        bases.Add("home",base);
        bases.Finish(P(strategy)+0x54);
        methods[5]=P(reinterpret_cast<void*>(AsEngineer));
        item[1]=s.Engineer();item[0x68/4]=8;
        stats32::Init(TextAt(item+0xc8/4),"factory");
        if (s.HasTemplate()) templates.Add("factory",factory);
        templates.Finish(P(construction)+0x24);
        for (U i=0;i<3;++i) faction[i].Init(maps[i],s.Id(i));
        construction[0x18/4]=P(maps);
        construction[0x1c/4]=construction[0x20/4]=P(maps+3);
        rulesTable[15]=P(reinterpret_cast<void*>(Lookup));
        factoryId=s.Id(s.Faction());
        factory[0x520/4]=Bits(4.f);factory[0x524/4]=Bits(5.f);
        for (U r:{0,1}) {
            Credit(s.Credit(0,r),8,r);
            local.Credit(s.Credit(1,r),8,r);
            bvser32::Word(Budget(r)+0x2c)=Bits(s.Demand(r));
            bvser32::Word(Budget(r)+0x30)=Bits(s.Production(r));
        }
        U* unit=factoryUnits[0];
        reinterpret_cast<unsigned char*>(unit)[0x18d]=s.Dead();
        unit[0x600/4]=P(installed);
        unit[0x604/4]=unit[0x608/4]=P(installed+4);
        for (U i=0;i<4;++i) {
            installed[i][0]=s.Active(i);
            stats32::Init(TextAt(installed[i]+1),upgrades[i]);
        }
        Call(0x928380,{0,0,0,0,P(status)});
        status[0x10c/4]=P(item);
        stats32::Init(TextAt(status+0xf0/4),"home");
        stats32::Init(Spec().one,s.Upgrade());
        Spec().number=s.Threshold();
    }
    ~Original() {
        brain.At(0xd4)=0;
        Call(0x927b40,{P(status)});
        for (auto& row:installed) stats32::Take(TextAt(row+1));
        stats32::Take(TextAt(item+0xc8/4));
    }
    bool CheckRule(U k,Sample s) {
        status[0xe8/4]=Spec().kind=k;
        return Call(0x928c50,{},{P(status),P(&brain),s.Builder() ? P(factoryUnits[0]):0})&255;
    }
};
} // namespace aicondfactory
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (auto f:{0x1084240,0x1084260,0xb661b0}) Call(f);
    return aicondfactory::Cases<aicondfactory::Original>(argc,argv);
}
