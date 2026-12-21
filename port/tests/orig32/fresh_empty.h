#pragma once
#include "fresh_game.h"

namespace freshgame {
static void __thiscall Attach(U,U wrapper) {
    Require(!attached);
    attached=wrapper;
    Run("dofile=nil loadfile=nil");
}
static void __thiscall Detach(U,U wrapper) {
    Require(attached==wrapper);
    attached=0;
}
static void __thiscall Tick(U,U wrapper) { Require(attached==wrapper); }
static void __thiscall Digest(U,U context,U log) {
    // An empty blueprint catalog still contributes its collection counts.
    U raw[0x1f8/4]{},sentinel[2]{P(sentinel),P(sentinel)};
    raw[0x54/4]=P(sentinel);
    Call(0x5b7070,{0,P(raw)},{context,log});
}
static U __thiscall EmptyCategory(void* rules,category32::Category* category,const char*) {
    category->Init();
    category->helper=P(rules);
    return P(category);
}
template<class F> void EmptyGame(const Request& d,bool player,F play) {
    World w{Sample(0)}; // empty catalog for both lookup and the initial digest
    w.rules.methods[3]=P(reinterpret_cast<void*>(Attach));
    w.rules.methods[4]=P(reinterpret_cast<void*>(Tick));
    w.rules.methods[5]=P(reinterpret_cast<void*>(Detach));
    w.rules.methods[51]=P(reinterpret_cast<void*>(EmptyCategory));
    w.rules.methods[52]=P(reinterpret_cast<void*>(Digest));
    RunGame(w,d,P(&w.rules),0,player,play);
}

static void Setup() {
    Register();
    watch32::Install();
    for (U fn:{0x1067ff0,0x1068010,0x1068c00,0x1068c10,0x1068c30,0x1068c50,0x1068c70}) Call(fn);
    StartServices();
}
static void Finish() {
    FinishServices();
    for (U fn:{0x109ef50,0x109ef20,0x109eec0,0x109ee60,0x109ee50,0x109ee30,0x109d5b0,0x109d550}) Call(fn);
    Call(0x109b920);
}
} // namespace freshgame
