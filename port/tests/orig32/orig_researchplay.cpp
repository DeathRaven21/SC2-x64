#include "fresh_empty.h"
#include "user_research.h"
#include "../researchplay_fixture.h"

namespace freshgame {
static void Play(U s,const ResearchPlan& p) {
    U army=Word(Word(s+0x938)+4*p.focusArmy);
    U def=Call(0x810000,{0,army},{0});
    Require(def && !Word(def) && !Word(def+4));
    U q=Word(army+0x278);
    Require(q && Word(q+16)==Word(q+20));
    clients::Host local{1,1,false};
    U send[2]{},decode[7]{},out=0;
    Call(0x5ddf70,{0,local.m},{P("local"),0,42,0});
    Call(0x7f0970,{P(send),local.m});
    Call(0x7ee400,{P(decode),0,P(&out)},{s,Word(s+0x8cc),attached});
    Call(0x4a4330,{local.m+4},{0,31,P(decode)});
    Call(0x7f09a0,{0,P(send)},{0});

    script32::State ui;
    local32::Driver driver{P(send),1};
    driver.memory[2]=local.m;
    researchui32::Army armies[2];
    researchui32::Database db(0);
    researchui32::View view(db,driver,armies);
    auto& shown=armies[p.focusArmy];
    view.Focus(p.focusArmy);
    researchui32::Technology tech;
    tech.Bind(shown,0);
    Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});

    for (U i=1;i<=28;++i) {
        if (i==1 || i==p.BoostBeat()) {
            driver.Set(i,0,1);
            Require(!ui.Run(i==1?p.Orders():p.Boost(),"@research"));
            U v=shown.Commands();
            Show(shown.data[0x2ac/4]);Show((Word(v+4)-Word(v))/8);
            Require(shown.Last());
            Show(Word(shown.Last()+4));
            Require((Word(q+16)!=Word(q+20))==(i==2));
        }
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{i});
        Show(Word(s+0x920));
        Show(Word(def));Show(Word(def+4));
        Show((Word(q+20)-Word(q+16))/8);
        for (U j=Word(q+16);j!=Word(q+20);j+=8) {
            U c=Word(j)-4;
            Require(c && Word(c+0x58)==army);
            Show(Word(c+0x40));Show(Word(c+0x44));Show(Word(c+0x48));
        }
        U cash=Word(army+0x274)+56;
        Show(Word(cash));Show(Word(cash+4));Show(Word(cash+8));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,s+0x58,P(digest)});
        for (auto word:digest) Show(word);
        ++Word(s+0x918);
        shown.Advance(i);
        db.Advance(i);
    }
    U cash=Word(army+0x274)+56;
    Require(Word(q+16)==Word(q+20) && Word(def)==p.Expected()+1 && (Word(def+4)&2));
    Require(Word(cash+8)==Bits(p.ResearchLeft()));
    Call(0x7ee440,{},{P(decode)});
}
} // namespace freshgame

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace freshgame;
    Setup();
    clients::Init();
    Call(0x1081b80);
    Call(0x1066560);
    Call(0xa40e50);
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):64;
    for (unsigned i=0;i<n;++i) {
        ResearchPlan plan(i);
        EmptyGame(plan,true,[&](U sim,const Request&) { Play(sim,plan); });
        Require(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    }
    Call(0x10b3cc0);
    Finish();
}
