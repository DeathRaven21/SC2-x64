#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../fxconsole_fixture.h"

namespace fxconsole {
using bvser32::Word;
static U sim[0xb70/4],rules[20],vt=P(rules),entities[4][48],bp[16],slots[18];
static U manager,count;
static U __thiscall Find(U self,const stats32::Text* text) {
    Require(self==P(&vt));
    auto mask=Lookup(text->c_str());
    Word(P(bp)+0x24)=((mask&4)>>2)|((mask&2)<<7)|((mask&1)<<16);
    return mask==8?0:P(bp);
}
static U __thiscall Construct(int army,U item,U owner,const float* p,U blueprint,bool flag) {
    Require(owner==manager && (!blueprint || blueprint==P(bp)));
    if (blueprint) {
        Parameter(p[0],p[1],p[2]);
        Creation(++count,army,flag);
    }
    Word(item)=P(slots);
    Word(item+4)=blueprint?count:0;
    Word(item+0x34)=Word(item+0x38)=item+0x34;
    return item;
}
static void __thiscall Release(U item,U flags) {
    Require(flags==1);
    if (Word(item+4)) Removed(Word(item+4));
    Call(0x74e3c0,{item+0x34});
    Call(0xbbc8a0,{},{item});
}
static void __thiscall Attach(U item,U who,int bone) {
    U i=(who-8-P(entities))/sizeof(entities[0]);
    Require(i<4 && who==P(entities[i])+8);
    Attached(i,Word(item+4),bone);
}
struct Driver {
    static void Setup() {
        console32::SetupCommands();
        Word(P(sim)+0x8cc)=P(&vt);
        rules[19]=P(reinterpret_cast<void*>(Find));
        slots[2]=P(reinterpret_cast<void*>(Release));
        slots[16]=P(reinterpret_cast<void*>(Attach));
        HookJump(0x73d2b0,reinterpret_cast<void*>(Construct));
        for (U f:{0x10774f0,0x1077520,0x1077560,0x1077590}) Call(f);
        for (auto* name:names) {
            auto* alias=console32::FindCommand(name);
            console32::TempText text(name);
            U command=Call(0x861f70,{},{P(&text)});
            Require(alias && command);
            std::printf("%s %s %u\n",alias->name,alias->help,Word(command+8)&255);
        }
    }
    static void Finish() {
        for (U f:{0x10ac0b0,0x10ac050,0x10ac040,0x10abfe0}) Call(f);
        console32::FinishCommands();
    }
    explicit Driver(U fidelity) {
        count=0;
        Word(0x15277f8)=fidelity;
        manager=Call(0x74e200,{},{P(sim)});
        Word(P(sim)+0x8c8)=manager;
    }
    void Blank(const float* p) {
        U item=Call(0x73f980,{0,manager},{floats::Bits(p[0]),floats::Bits(p[1]),floats::Bits(p[2]),0,4,0});
        Require(item && !Word(item+4));
    }
    void Execute(U k,const std::vector<const char*>& args,const float* p,U n) {
        console32::TempArgs words;
        for (auto* arg:args) words.Push(arg);
        U ids[4]{},selection[]{0,0,P(ids),P(ids+n)};
        for (U i=0;i<n;++i) ids[i]=P(entities[i])+8;
        console32::TempText text(names[k]);
        U command=Call(0x861f70,{},{P(&text)});
        Require(Word(command+12)==(k?0x7403f0u:0x740370u));
        Call(Word(command+12),{},{P(sim),P(&words),P(p),0,P(selection)});
    }
    void Collect() { Call(0x74e500,{0,manager}); }
    ~Driver() { Call(0x74e390,{0,manager},{1}); }
};
} // namespace fxconsole
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return fxconsole::Cases<fxconsole::Driver>(argc,argv);
}
