#include "steam_owner.h"
#include "gsm_game.h"
#include "../steamattempt_fixture.h"

namespace steamattempt32 {
using namespace steamowner32;
using steamattempt::Case;
using gamefinder32::WideAt;
using gamefinder32::Rating;
using sti32::strings::Text;
inline Id __thiscall Create(void*,int type,U count) { return static_cast<Case*>(t)->Create(type,count); }
struct Game { U fields[0x1b8/4]; };
inline U __stdcall Join(U player,Game game) {
    auto& c=*static_cast<Case*>(t);
    Case::Game(WideAt(P(&game)),game.fields[0x40/4],game.fields[0x20/4]);
    bool ok=c.Host(WideAt(player),Text(player+0x40).c_str(),Rating(player+0x0c),
                   Word(player+0x10),B(player+0x29),B(player+0x2a),B(player+0x36),
                   Rating(player+0x38));
    Call(0xa77ab0,{},{P(&game)});
    return ok;
}
inline void __cdecl Notify(U session,U event,U p) {
    Check(!session);
    auto word=[](U x) { return Word(x)&0xffff; };
    Case::Notify(false,event,word(p),word(p+2),Text(p+4).c_str(),word(p+0x20),
                 Text(p+0x24).c_str(),word(p+0x40));
}
inline void Prepare() {
    steamowner32::Prepare();
    match[12]=Func(Create);
    HookJump(0xaeaf00,reinterpret_cast<void*>(Join));
}
struct Original : Runtime {
    Case& c;
    U stats[8]{},entries[181*7]{};
    explicit Original(Case& data):Runtime(data),c(data) {}
    void Show() {
        Case::Status(Word(platform+0x18),Word(platform+0x24),Word(platform),
                     Rating(platform+0x2c),Rating(platform+0x38));
    }
    void Exercise() {
        gsmgame::Record game;
        U p=P(&game);
        gsmgame::Transfer(p,c.index,false);
        Word(p+0x1a0)=c.mode();
        gsmgame::Player(p,0,c.slot(0));
        Call(0xad4790,{},{platform+0x370,p});
        Call(0xad4790,{},{platform+0x40,p});
        stats[4]=P(entries);
        stats[6]=1;
        entries[0xb3*7+3]=U(c.disconnects());
        entries[0xb4*7+3]=U(c.completions());
        Word(platform+0x654)=P(stats);
        Word(platform+0x1c)=Func(Notify);
        Word(platform+4)=c.ranked()?2:1;
        Word(platform+0x24)=1;
        Word(platform+0x20)=c.rating();
        Word(platform+0x1f8)=U(c.ladder());
        Word(platform+0x1fc)=c.faction();
        Word(platform+0x200)=c.flag();
        float spread=c.spread();
        std::memcpy(reinterpret_cast<void*>(platform+0x38),&spread,4);
        Call(c.ranked()?0xb00ae0:0xb00a60,{0,platform});
        Show();
        for (U i=0;i<3;++i) {
            Word(platform+0x2c)=0;
            Call((i+c.index/20)%2?0xb012a0:0xb01300,{0,0,0,0,platform});
            Show();
        }
        Word(platform+0x24)=14;
        Call(c.ranked()?0xb01080:0xb00e60,{0,0,0,0,platform});
        Show();
    }
};
} // namespace steamattempt32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamattempt32::Prepare();
    return steamattempt::Run<steamattempt32::Original>(argc,argv);
}
