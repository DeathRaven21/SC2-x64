#include "sim_army.h"
#include "../armyimpl_fixture.h"

namespace armyimpl {
using bvser32::Word;
struct Owner {
    U* vt;
    U calls=0;
    static void __thiscall Release(Owner* self,U deleting) {
        Require(deleting==1);
        ++self->calls;
    }
};
void Owners(U a) {
    struct Field { U offset,cleanup,edge; };
    const Field fields[]{
        {0x26c,0x8121c0,0x1024910},{0x270,0x812220,0x102491d},
        {0x274,0x812280,0x102492a},{0x278,0x8122c0,0x1024937},
        {0x27c,0x812330,0x1024944},{0x2b4,0x812530,0x1024979},
        {0x2b8,0x8125a0,0x1024986}
    };
    for (auto f:fields) {
        // Both CArmyImpl lifetime tables select the same field and deleter.
        for (U edge:{f.edge,f.edge+0xc0}) {
            Require(Word(edge-4)==f.offset);
            Require(edge+5+Word(edge+1)==f.cleanup);
        }
        U slot=a+f.offset;
        Require(!Word(slot));
        Call(f.cleanup,{slot});
        U table[3]{};
        Owner probe{table};
        U ring[2]{};
        switch (f.offset) {
        case 0x274: {
            U economy=Call(0xefe00e,{},{0x84});
            Call(0x8a2f60,{economy});
            Word(slot)=economy;
            ring[0]=ring[1]=economy+0x7c;
            Word(economy+0x7c)=Word(economy+0x80)=P(ring);
            break;
        }
        case 0x278: Word(slot)=Call(0x80b010,{},{Call(0xefe00e,{},{0x28}),a});break;
        case 0x2b4: Word(slot)=Call(0x80ae40,{},{Call(0xefe00e,{},{0x2c}),0});break;
        case 0x2b8: Word(slot)=Call(0x82ce90,{},{Call(0xefe00e,{},{0x30})});break;
        default:
            table[f.offset==0x26c ? 2:0]=P(reinterpret_cast<void*>(Owner::Release));
            Word(slot)=P(&probe);
        }
        Require(Word(slot)!=0);
        Call(f.cleanup,{slot});
        Word(slot)=0;
        if (f.offset==0x274) Require(ring[0]==P(ring) && ring[1]==P(ring));
        Show(probe.calls);
    }
}
void Test(U type,U i) {
    alignas(8) U storage[0x320/4]{},ref[2]{};
    if (i&1) Call(0x816120,{},{P(ref),P(storage)});
    else Call(0x816080,{},{P(ref)});
    U a=ref[0];
    Require(ref[1]==type && Word(a)==0x137c9bc);
    for (U getter:{0x80b640,0x80b6b0,0x80b6c0,0x80b6e0,0x80b7a0,0x80bcc0,0x80b6d0})
        Require(!Call(getter,{0,a}));
    Require(!*reinterpret_cast<const char*>(Call(0x80b690,{0,a})));
    Require(!Word(a+0x288) && !Word(a+0x294) && !Word(a+0x2f4) && Word(a+0x2c0)==Word(a+0x2c4));
    Owners(a);
    Case d(i);
    alignas(8) U text[7]{};
    text[6]=15;
    Call(0x405770,{0,P(text)},{P(d.argument.c_str()),U(d.argument.size())});
    Call(0x80b670,{0,a},{P(text)});
    Call(0x4034a0,{0,P(text)});
    auto* name=reinterpret_cast<const char*>(Call(0x80b690,{0,a}));
    Require(d.argument==name);
    Call(0x80b730,{0,a},{U(d.found)});Call(0x80b860,{0,a},{U(d.set)});
    Call(0x80bc20,{0,a},{Raw(d.minutes)});
    Call(0x80bc40,{0,a},{Raw(d.radius)});
    Call(0x80bc60,{0,a},{Raw(d.x),Raw(d.z)});
    Word(a+0x310)=d.caps[0];Word(a+0x314)=d.caps[1];Word(a+0x318)=d.caps[2];
    Show(Call(0x80b740,{0,a})&255);Show(Call(0x80b870,{0,a})&255);
    for (U at:{0x1f4,0x1f8,0x1fc,0x200}) Show(Word(a+at));
    for (U getter:{0x80bc80,0x80bc90,0x80bca0}) Show(Call(getter,{0,a}));
    U sim[0xb70/4]{},rng[628]{},terrain[]{0,d.w+1,d.h+1},map=P(terrain);
    Call(0x411580,{d.seed,0,P(rng)});
    sim[0x8d0/4]=P(&map);sim[0x924/4]=P(rng);
    Word(a+0x268)=P(sim);
    Require(Call(0x80b640,{0,a})==P(sim));
    for (int trial=0;trial<5;++trial) {
        Call(0x80e460,{0,a});
        Show(Word(a+0x1ec));Show(Word(a+0x1f0));
    }
    std::puts(name);
    Call(i&1?0x816180:0x816100,{},{a});
}
} // namespace armyimpl

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterAbility();
    army32::RegisterVariables();
    simarmy32::Register();
    Call(0x107da50);
    Call(0xb661b0);
    auto type=bptest::Describe(0x1558c08,0x320);
    armyimpl::Require(type==0x18e2f20 && Call(0x814760)==type);
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):512;
    for (unsigned i=0;i<n;++i) armyimpl::Test(type,i);
    bptest::ReleaseType(type);
    Call(0x10afb10);Call(0x10afae0);Call(0x10afa80);
}
