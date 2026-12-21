#include "fresh_script.h"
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
    Run(d.probe);
    for (U j=0;j<d.count;++j) {
        auto cash=Word(Word(first+4*j)+0x274);
        for (U k=0;k<6;++k) Show(Word(cash+8+4*k));
    }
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
    return freshscript::Cases<armyinitlua::Trial>(argc,argv,
        {0x1067a50,0xb661b0,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,
         0x81f8a0,0x81f990,0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},armyinitlua::Play);
}
