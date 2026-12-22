#include "steam_owner.h"
#include "gsm_game.h"
#include "../steamranked_fixture.h"

namespace steamranked32 {
using namespace steamowner32;
using steamranked::Case;
using gamefinder32::WideAt;
using gamefinder32::Rating;
using sti32::strings::Text;
inline void Notify(bool ranked,U manager,U event,U note) {
    Check(!manager);
    Case::Match(ranked,event,Word(note)&65535,Word(note+2)&65535,Text(note+4).c_str(),Word(note+0x20)&65535);
}
inline void __cdecl Ranked(U manager,U event,U p) { Notify(true,manager,event,p); }
inline void __cdecl Quick(U manager,U event,U p) { Notify(false,manager,event,p); }
inline U __stdcall Request(U) { Case::Request();return 1; }
inline U __stdcall Store(U) { return Case::Store(); }
inline void __thiscall Recover(U index,U score) { Case::Recover(index,WideAt(score)); }
inline U __thiscall Exit(U,U reason,U now) { Case::Exit(int(reason),!!now);return 1; }
inline void Prepare() {
    steamowner32::Prepare();
    HookJump(0xc5d720,reinterpret_cast<void*>(Ranked));
    HookJump(0xc59830,reinterpret_cast<void*>(Quick));
    HookJump(0xb059e0,reinterpret_cast<void*>(Request));
    HookJump(0xb05ab0,reinterpret_cast<void*>(Store));
    HookJump(0xb0a010,reinterpret_cast<void*>(Recover));
    HookJump(0xaf0080,reinterpret_cast<void*>(Exit));
}
struct Original : Runtime {
    Case& c;
    U stats[8]{},entries[181*7]{};
    explicit Original(Case& value):Runtime(value),c(value) {}
    void Show(U success) {
        Case::State(success,Word(platform),Word(platform+4),Word(platform+0x24),Word(platform+0x18),
                    int(Word(platform+0x1f8)),Word(platform+0x1fc),Word(platform+0x200),
                    Word(platform+0x20),Rating(platform+0x38),Word(platform+0x390),
                    B(platform+0x50c),Word(platform+0x510),B(platform+0x515),
                    Rating(platform+0x518),Rating(platform+0x51c));
    }
    void Exercise() {
        B(0x18f2340)=c.enabled();
        gsmgame::Record game;
        U p=P(&game);
        gsmgame::Transfer(p,c.index,false);
        gsmgame::Player(p,0,c.index);
        stats[4]=P(entries);
        stats[6]=c.ready();
        if (c.ready()) {
            entries[0xad*7+3]=c.started();
            entries[0xae*7+3]=c.finished();
            entries[0xb0*7+3]=c.prior();
            entries[0xb1*7+3]=c.rounds();
            for (U field:{101u,175u,178u}) {
                auto value=c.score(field);
                std::memcpy(entries+field*7+4,&value,4);
            }
        }
        Word(platform+0x654)=c.haveStats()?P(stats):0;
        U values[]{c.mode(),c.faction(),U(c.challenge())};
        // Seed the previous-rejection set so clearing it actually releases nodes.
        for (U k=0;k<c.index%8;++k) {
            auto id=c.Key(k);
            U out[2]{};
            Call(0xafc120,{P(&id),0,0,0,P(out)},{platform+0x220});
        }
        auto start=[&] {
            return (c.ranked()?Call(0xb01360,{},{platform,p,P(values)}):
                     Call(0xb01730,{0,0,0,0,platform,P(values)},{p}))&255;
        };
        U ok=start();
        Show(ok);
        if (ok) {
            Check(!Word(platform+0x228));
            Check(!start());
        }
        Case::Profile(entries[0xad*7+3],entries[0xae*7+3],Rating(P(entries)+101*28+16),Rating(P(entries)+178*28+16));
        if (c.ranked()) Call(0xb01670,{0,0,0,0,0,platform});
        else Call(0xb01700,{platform});
        Show(ok);
        B(0x18f2340)=0;
    }
};
} // namespace steamranked32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamranked32::Prepare();
    return steamranked::Run<steamranked32::Original>(argc,argv);
}
