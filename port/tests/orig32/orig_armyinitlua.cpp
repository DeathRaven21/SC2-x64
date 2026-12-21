#include "army_setup_forms.h"
#include "../armyinitlua_fixture.h"

namespace armyinitlua {
static U __cdecl Option(const char* option,U unused) {
    if (!std::strcmp(option,"/noinitialunits")) return skip;
    return freshgame::Arg(option,unused);
}
static void Play(U sim,const Trial& d) {
    HookJump(0x41f790,reinterpret_cast<void*>(Option));
    auto first=Word(sim+0x938),army=Word(first);
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,army},{P(pos)});
    Word(army+0x308)=0;
    for (U j=0;j<d.count;++j) {
        U side=Word(first+4*j);
        Word(side+0x204)=Bits(d.Active(j));
        Word(side+0x208)=Bits(d.Bonus(j));
    }
    Run(d.probe);
    for (U j=0;j<d.count;++j) {
        U side=Word(first+4*j);
        Show(Word(side+0x194)&255);Show(Word(side+0x190));
        for (U off:{0x168,0x16c,0x170}) Show(Word(side+off));
        auto cash=Word(side+0x274);
        for (U k=0;k<6;++k) Show(Word(cash+8+4*k));
    }
    auto byte=[](U p)->unsigned char& { return *reinterpret_cast<unsigned char*>(p); };
    Word(sim+0x954)=d.pattern%3==2?0xff:d.pattern%3;
    byte(sim+0x906)=(d.pattern&4)!=0;
    for (U j=0;j<d.count;++j) byte(Word(first+4*j)+0x1e8)=bool((d.pattern+j)&8);
    Run(d.configure);
    for (U j=0;j<d.count;++j) {
        U side=Word(first+4*j);
        for (U off:{0x168,0x16c,0x170}) Show(Word(side+off));
        U name=side+0x174;
        std::printf("[%s] ",reinterpret_cast<char*>(Word(name+24)<16 ? name+4:Word(name+4)));
        Show(byte(side+0x195));Show(byte(side+0x196));Show(byte(side+0x197));
        U allowed=side+0x1a0;
        Show(Word(allowed));Show((Word(allowed+12)-Word(allowed+8))/4);
        for (U p=Word(allowed+8);p!=Word(allowed+12);p+=4) Show(Word(p));
        byte(side+0x1e8)=false;
    }
    Show((Word(sim+0x910)-Word(sim+0x90c))/4);
    for (U p=Word(sim+0x90c);p!=Word(sim+0x910);p+=4) Show(Word(p));
    U actor=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0});
    Verify(bool(actor)!=skip);
    if (actor) {
        Show(Word(actor+0x190));
        for (U i=0;i<7;++i) Show(Word(actor+0x98+4*i));
    }
    auto state=[&] {
        U allowed=army+0x1c8;
        Show(Word(allowed));Show((Word(allowed+12)-Word(allowed+8))/4);
        for (U p=Word(allowed+8);p!=Word(allowed+12);p+=4) Show(Word(p));
        if (actor) {
            auto* dirty=reinterpret_cast<unsigned char*>(actor+0x186);
            Show(*dirty);
            *dirty=0;
        }
    };
    state();
    Run(d.add);
    state();
    Run(d.remove);
    state();
}
} // namespace armyinitlua

int main(int argc,char** argv) {
    return freshscript::ArmyCases<armyinitlua::Trial>(argc,argv,
        {0x1067a50,0xb661b0},armyinitlua::Play);
}
