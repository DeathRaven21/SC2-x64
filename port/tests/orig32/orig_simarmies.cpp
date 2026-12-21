#include "army_create.h"
#include "entity_catch.h"
#include "../simarmies_fixture.h"

namespace simarmies {
using bvser32::Word;

// The two native catches resume after the failed callback. Validate their
// frames directly, then let the original protected-call cleanup restore the
// script stack without throwing an MS exception across the fixture ABI.
static void Handler(U info,U handler,U resume,U state) {
    U block=Word(info+16),entry=Word(block+16);
    Require(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    Require(Word(block)==state && Word(block+4)==state && Word(block+8)==state+1);
    Require(Word(entry)==9 && Word(entry+4)==0x151cc68 && Word(entry+12)==handler);
    U frame[40]{};
    frame[39]=state;
    Require(entitycatch32::InvokeCatch(handler,P(frame+40))==resume);
    Require(frame[39]==(state==6 ? 5:state));
}
static unsigned errors;
static void __cdecl CatchError(U vm) { Require(vm!=0);++errors; }

void Test(const Batch& d) {
    World w(d);
    U keys[4][5]{},sources[4][9]{};
    Launch launch[4]{Launch(d.mask),Launch(d.mask+1),Launch(d.mask+2),Launch(d.mask+3)};
    static_assert(sizeof(Launch)==32);
    U launches[]{0,P(launch),P(launch+d.count),P(launch+4)};
    U setup[]{0,P(keys),P(keys+d.count),P(keys+4)};
    blueprint32::Run(w.vm,d.Source());
    for (U j=0;j<d.count;++j)
        blueprint32::Get(P(w.vm.wrapper),keys[j],("setup"+std::to_string(j)).c_str());
    Word(w.sim+0xb18)=d.focusArmy;
    Word(w.sim+0x93c)=P(w.list+d.initial);
    Word(w.sim+0x948)=P(sources);
    for (U j=0;j<2;++j) {
        sources[j][7]=15;
        platoon32::Assign(P(sources[j]+1),d.Player(j));
    }
    for (U j:{0u,1u,255u}) {
        Word(w.sim+0x954)=j;
        U name=Call(0x879400,{0,w.sim});
        Name(reinterpret_cast<const char*>(name));
    }
    for (U j=0;j<2;++j) Call(0x4034a0,{0,P(sources[j]+1)});
    errors=0;
    Call(0x878e80,{},{w.sim,P(launches),P(setup),P(w.options)});
    Require(Word(w.sim+0x93c)==P(w.list+d.count));
    Call(0x879120,{0,P(w.options)},{w.sim});
    U fail=(d.id/3)%4;
    U expected=fail && fail<=d.count ? 1:0;
    if (fail==1 && ((d.id/5)%5==0 || (d.id/5)%5==4)) {
        for (U j=0;j<d.count;++j)
            if (!*reinterpret_cast<unsigned char*>(w.list[j]+68)) ++expected;
    }
    Require(errors==expected);
    Show(w.vm.Top());
    if (w.vm.Top()) Call(0x426690,{},{w.vm.Get(),U(w.vm.Top())});
    Name(blueprint32::Result(w.vm).c_str());
    for (U j=0;j<d.count;++j) {
        auto a=w.list[j];
        blueprint32::Release(keys[j]);
        Require(a && Word(a+8)==j);
        Show(*reinterpret_cast<unsigned char*>(a+0x140));
        Show(Word(Word(a+0x150)));
        Show(Word(a+0x1ec));Show(Word(a+0x1f0));
    }
    for (U j=0;j<d.count;++j) {
        Call(0x80bff0,{0,w.list[j]},{1});
        w.list[j]=0;
    }
    Require(!taskcounts32::Count(0x632a40) && !taskcounts32::Count(0x8497c0));
    std::putchar('\n');
}
} // namespace simarmies
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace simarmies;
    Register();
    Handler(0x14f6094,0x8790b2,0x8790b8,3);
    Handler(0x1461574,0x879364,0x879371,6);
    HookJump(0xed0e50,reinterpret_cast<void*>(CatchError));
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):96;
    for (unsigned i=0;i<n;++i) Test(Batch(i));
    Call(0x109b920);
}
