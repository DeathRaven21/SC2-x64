#include "steam_owner.h"
#include "gsm_game.h"
#include "../steammatch_fixture.h"

namespace steammatch32 {
using namespace steamowner32;
using steammatch::Case;
using sti32::strings::Text;
inline U manager=0;
inline U Short(U p) { return Word(p)&65535; }
struct VoicePlayer { U fields[41]; };
inline void __stdcall Voice(VoicePlayer player) {
    Case::Voice(player.fields[4],Text(P(&player)+0x40).c_str());
    Call(0xa7c6f0,{},{P(&player)});
}
inline void __cdecl Boards() { Case::Boards(); }
inline void __cdecl Notice(U session,U event,U note) {
    Check(!session || session==manager);
    Case::Notify(!!session,event,Short(note),Short(note+2),Text(note+4).c_str(),
                 Short(note+0x20),Text(note+0x24).c_str(),Short(note+0x40));
}
inline U __stdcall Read(U out) {
    if (!static_cast<Case*>(t)->readable()) return 0;
    return Call(0xad82d0,{0,manager},{out});
}
inline U __stdcall Store(U) { std::printf(" store");return 1; }
inline void Prepare() {
    steamowner32::Prepare();
    HookJump(0xa9b270,reinterpret_cast<void*>(Voice));
    HookJump(0xb09800,reinterpret_cast<void*>(Boards));
    HookJump(0xaeea40,reinterpret_cast<void*>(Read));
    HookJump(0xb05ab0,reinterpret_cast<void*>(Store));
}
struct Original : Runtime {
    Case& c;
    U stats[8]{},entries[181*7]{};
    explicit Original(Case& value):Runtime(value),c(value) {}
    void Exercise() {
        gsmgame::Record game;
        U p=P(&game);
        if (c.slotPresent(0)) gsmgame::Player(p,0,c.slot(0));
        if (c.slotPresent(1)) gsmgame::Player(p,1,c.slot(1));
        Word(p+0x40)=c.key(0);
        B(p+0xd1)=c.startVoice();
        B(p+0x1a5)=c.ranked();
        manager=Call(0xad5420,{},{p,c.key(c.index%2)});
        Word(0x18f2088)=manager;
        Word(platform)=c.state();
        Word(platform+4)=c.kind();
        Word(platform+0x1c)=c.listener()?Func(Notice):0;
        Word(platform+0x20)=c.rating();
        auto range=c.range();
        std::memcpy(reinterpret_cast<void*>(platform+0x38),&range,4);
        Word(platform+0x35c)=U(c.Key(31));
        Word(platform+0x360)=U(c.Key(31)>>32);
        stats[4]=P(entries);
        stats[6]=1;
        Word(platform+0x654)=c.stats()?P(stats):0;
        if (!c.stats()) Word(platform+0x65c)=0;
        Call(0xb00840,{},{platform,0,7});
        Call(0xb00840,{},{platform,manager,13});
        U joined=Call(0xb00380,{},{platform,manager})&255;
        U launched=Call(0xb004e0,{},{platform})&255;
        Check((Call(0xb02dc0,{0,0,0,0,platform})&255)==(Word(platform)==6));
        Case::Result(joined,launched,Word(platform),Word(platform+0x24),Word(platform+0x204),
                     entries[0xad*7+3],entries[0xae*7+3],gamefinder32::Rating(P(entries)+0xaf*28+16),
                     entries[0xb0*7+3],entries[0xb1*7+3]);
        Word(0x18f2088)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
};
} // namespace steammatch32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steammatch32::Prepare();
    return steammatch::Run<steammatch32::Original>(argc,argv);
}
