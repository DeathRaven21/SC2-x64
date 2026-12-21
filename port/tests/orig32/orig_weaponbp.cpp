#include "weapon.h"
#include "anim.h"
#include "entity_category.h"
#include "../weaponbp_fixture.h"
#include "../blueprint_catalog.h"

namespace weaponbp {
using weapon32::Lookup;
using weapon32::Word;
using weapon32::Slot;
using weapon32::Weapon;

struct Rules : rules32::Rules {
    Rules() : rules32::Rules(0xac) { vt[0xcc/4]=P(reinterpret_cast<void*>(Parse)); }
    static category32::Category* __thiscall Parse(Rules* rules,category32::Category* out,const char* name) {
        out->Init();
        out->helper=P(rules);
        Category(name,[&](U value) { Check(out->Add(value)); });
        return out;
    }
};

struct Driver : anim32::Fixture {
    Rules rules;
    Weapon w{};
    U t=Lookup(weapon32::Descriptor);

    void Describe() {
        for (U desc:{0x153a648u,0x153a678u,0x153a6a4u}) {
            U e=Lookup(desc);
            Check(!Word(e+0x64));
            for (U p=Word(e+0x6c);p<Word(e+0x70);p+=8)
                std::printf("%s %d %s\n",anim32::Name(e),int(Word(p)),reinterpret_cast<char*>(Word(p+4)));
            for (int pass=0;pass<2;++pass) {
                U copy[30]{};
                Call(0x41f430,{},{P(copy)});
                copy[0]=Word(e);
                Call(Slot(e,9),{0,P(copy)});
                if (pass) Call(Slot(e,2)+32,{0,0,0,0,P(copy)});
                else Call(Slot(e,2),{0,P(copy)},{0});
                Check(copy[0]==0x131f4a4);
            }
        }
        anim32::Metadata(Lookup(0x153a6cc),0x98,0x5a9230);
        anim32::Metadata(Lookup(0x153a6f8),0xb8,0x5a93e0);
        anim32::Metadata(Lookup(0x153a724),0x14,0x5a95b0);
        anim32::Metadata(t,weapon32::Size,0x5a9770);
        const U types[]={0x153a724,0x153a648,0x153a6cc,0x153a6a4,0x153a6f8,0x153a678};
        for (U i=0;i<6;++i) Check(Call(0x5aca40+i*32)==Lookup(types[i]));
        Check(Call(0x5acb20)==t && Word(0x18d2b64)==0x7f800000 && !Word(0x18d2dac));
        U ammo[5]={1,2,3,4,5};
        Check(Call(0x5a8020,{P(ammo)})==P(ammo) && ammo[0]==0x41200000);
        Check(!ammo[1] && !ammo[2] && !ammo[3] && !ammo[4]);
        for (U fn:{0x5aa000u,0x5aa050u,0x5aa650u,0x5aa080u,0x5aa110u,0x5aa140u,0x5aa6b0u,0x5aa170u}) Call(fn);
        Check(Word(t+0x10)==0x5aa030 && Word(t+0x18)==0x5aa1a0 && Word(t+0x50)==0x5ac840);
    }
    void Make(const std::string& name) {
        w.Init(rules,name);
        bptest::CheckObject(P(&w),t);
        Check(Word(P(&w)+0x3bc)==1 && Word(P(&w)+0x284)==P(&rules));
    }
    void LoadWeapon() { w.bp.Load(vm); }
    void Trace() {
        U caps=P(&w)+0x144,disallow=P(&w)+0x1dc;
        std::printf(" maps %u %u",Word(caps+0x94),Word(disallow+0xb4));
        for (U layer:{0u,1u,2u,4u,8u,16u,127u,5u}) {
            std::printf(" %u:",Call(0x5a7ab0,{0,0,0,0,caps},{layer}));
            category32::Category c{};
            Check(Call(0x5a7f60,{0,0,0,0,P(&c)},{disallow,layer})==P(&c));
            Check(!c.helper || c.helper==P(&rules));
            std::printf("%d,%u",!!c.helper,c.first);
            for (U* p=c.begin;p!=c.end;++p) std::printf(",%08x",*p);
            c.Reset();
        }
    }
    void Drop(bool alt) {
        if (alt) Call(0x5a86c0,{},{P(&w)});
        else w.Drop();
    }
};
static U Create(U,rules32::Rules& rules) {
    auto* w=static_cast<Weapon*>(std::calloc(1,sizeof(Weapon)));
    w->Init(rules,"initial");
    return P(w);
}
} // namespace weaponbp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    anim32::RegisterBase();
    for (uint32_t a:{0x10655e0u,0x1065600u,0x1067cf0u,0x1067d10u,0x1067e10u,0x1067e30u,0x1068a30u}) Call(a);
    weapon32::RegisterWeapon();
    Call(0x106a050);
    Call(0xb661b0);
    int result=weaponbp::Cases<weaponbp::Driver>(argc,argv);
    if (argc<=1 || std::string(argv[1])!="--input") {
        catalogtest::Driver catalog(weapon32::Lookup(weapon32::Descriptor),0xac,weaponbp::Create);
        catalogtest::Run(catalog,argc>1 ? std::atoi(argv[1]) : 128,false,"weaponbp32.tmp");
    }
    weaponbp::Check(!weapon32::Word(Call(0x5488b0)+0x24));
    for (uint32_t a:{0x10a18d0u,0x10a18a0u,0x10a1870u,0x10a1810u,0x10a17b0u,0x10a1750u,0x10a16f0u,
                     0x10a16e0u,0x10a16d0u,0x10a16c0u,0x10a1950u}) Call(a);
    return result;
}
