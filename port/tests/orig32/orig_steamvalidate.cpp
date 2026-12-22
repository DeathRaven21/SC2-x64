#include "steam_owner.h"
#include "gsm_game.h"
#include "../steamvalidate_fixture.h"

namespace steamvalidate32 {
using namespace steamowner32;
using steamvalidate::Case;
using sti32::strings::Text;
inline U manager=0;
inline U Short(U p) { return Word(p)&65535; }
inline void __cdecl Notice(U session,U event,U note) {
    Check(!session || session==manager);
    Case::Notify(!!session,event,Short(note),Short(note+2),Text(note+4).c_str(),
                 Short(note+0x20),Text(note+0x24).c_str(),Short(note+0x40));
}
inline U __stdcall Read(U out) {
    if (!static_cast<Case*>(t)->readable()) return 0;
    return Call(0xad82d0,{0,manager},{out});
}
inline void __stdcall Fail(Id lobby) {
    Check(lobby==t->Key(31));
    Case::Fail();
}
inline void Prepare() {
    steamowner32::Prepare();
    HookJump(0xaeea40,reinterpret_cast<void*>(Read));
    HookJump(0xaeae60,reinterpret_cast<void*>(Fail));
}
struct Original : Runtime {
    Case& c;
    explicit Original(Case& value):Runtime(value),c(value) {}
    void Exercise() {
        gsmgame::Record game;
        U g=P(&game);
        gsmgame::Player(g,0,c.slot(0));
        gsmgame::Player(g,1,c.slot(1));
        Word(g+0x40)=c.key(0);
        manager=Call(0xad5420,{},{g,c.key(0)});
        Word(0x18f2088)=manager;
        Word(platform)=c.state();
        Word(platform+4)=c.kind();
        Word(platform+0x18)=c.action();
        Word(platform+0x1c)=c.listener()?Func(Notice):0;
        Word(platform+0x20)=c.rating();
        Word(platform+0x24)=c.progress();
        auto range=c.range();
        std::memcpy(reinterpret_cast<void*>(platform+0x38),&range,4);
        Word(platform+0x35c)=U(c.Key(31));
        Word(platform+0x360)=U(c.Key(31)>>32);
        gsmplayer::Record remote;
        U p=P(&remote);
        gsmplayer::Transfer(p,c.slot(c.remote()),false);
        auto rank=c.remoteRating();
        std::memcpy(reinterpret_cast<void*>(p+0xc),&rank,4);
        U accept=Call(0xb03230,{platform},{Word(p),Word(p+4)})&255;
        U validate=Call(0xb02910,{0,0,0,0,platform,p})&255;
        U remove=Call(0xb02a70,{0,p},{platform})&255;
        Case::Result(accept,validate,remove,Word(platform),Word(platform+0x24),Word(platform+0x18));
        Word(0x18f2088)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
};
} // namespace steamvalidate32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamvalidate32::Prepare();
    return steamvalidate::Run<steamvalidate32::Original>(argc,argv);
}
