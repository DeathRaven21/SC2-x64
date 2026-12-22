#include "steam_owner.h"
#include "gsm_game.h"
#include "../steamcreate_fixture.h"

namespace steamcreate32 {
using namespace steamowner32;
using steamcreate::Case;
using gamefinder32::WideAt;
using gamefinder32::Rating;
using sti32::strings::Text;
inline U manager=0;
inline Id __thiscall Create(void*,int type,U count) { return static_cast<Case*>(t)->Create(type,count); }
inline bool __thiscall Metadata(void*,Id id,const char* key,const char* value) {
    return Case::Metadata(id,key,value);
}
inline U __thiscall Host(U,U player) {
    auto& c=*static_cast<Case*>(t);
    return c.Host(WideAt(player),Text(player+0x40).c_str(),Rating(player+0x0c),
                  Word(player+0x10),B(player+0x29),B(player+0x2a),B(player+0x36),
                  Rating(player+0x38))?manager:0;
}
struct Player { U fields[41]; };
inline void __stdcall Voice(Player player) {
    Case::Voice(player.fields[4],Text(P(&player)+0x40).c_str());
    Call(0xa7c6f0,{},{P(&player)});
}
inline void __stdcall HostResult(U active) { Case::Result((active&255)!=0); }
inline void __cdecl Boards() { Case::Boards(); }
inline void __cdecl Notify(U session,U event,U p) {
    Check(!session || session==manager);
    auto word=[](U x) { return Word(x)&0xffff; };
    Case::Notify(!!session,event,word(p),word(p+2),Text(p+4).c_str(),word(p+0x20),
                 Text(p+0x24).c_str(),word(p+0x40));
}
inline void Prepare() {
    steamowner32::Prepare();
    match[12]=Func(Create);
    match[19]=Func(Metadata);
    HookJump(0xa9b270,reinterpret_cast<void*>(Voice));
    HookJump(0xb09800,reinterpret_cast<void*>(Boards));
    HookJump(0xaeec40,reinterpret_cast<void*>(Host));
    HookJump(0xaf06a0,reinterpret_cast<void*>(HostResult));
}
struct Original : Runtime {
    Case& c;
    gsmgame::Record game;
    U p=P(&game);
    U stats[8]{},entries[181*7]{};
    explicit Original(Case& data):Runtime(data),c(data) {
        gsmgame::Transfer(p,c.index,false);
        B(p+0xd1)=c.network();
        Word(p+0x1a0)=c.mode();
        gsmgame::Player(p,0,c.slot(0));
        gsmgame::Player(p,1,c.slot(1));
        Word(0x18f2088)=manager=Call(0xad5420,{},{p,c.key(0)});
        stats[4]=P(entries);
        stats[6]=1;
        entries[0xb3*7+3]=U(c.disconnects());
        entries[0xb4*7+3]=U(c.completions());
        Word(platform+0x654)=P(stats);
        Word(platform+0x1c)=Func(Notify);
    }
    ~Original() {
        Word(0x18f2088)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Start() {
        if (c.rankedRequest()) {
            Word(platform+4)=c.kind();
            Word(platform+0x24)=c.progress();
            Word(platform+0x20)=c.rating();
            Word(platform+0x1f8)=U(c.ladder());
            Word(platform+0x1fc)=c.faction();
            Word(platform+0x200)=c.flag();
            Call(0xad4790,{},{platform+0x370,p});
            Call(0xb018f0,{0,platform+0x370,0,0,0,platform});
        } else {
            std::printf(" begun%u",Call(0xb02820,{0,platform},{p})&255);
            Check(!(Call(0xb02820,{0,platform},{p})&255));
        }
    }
    void Result(Id lobby,U result,bool failed) {
        if (!WideAt(platform+0x2b8)) {
            Call(0xb023c0,{},{platform,result,U(lobby),U(lobby>>32)});
            return;
        }
        U payload[4]={result,0,U(lobby),U(lobby>>32)};
        U cb=platform+0x2a8;
        Call(Word(Word(cb)),{0,cb},{P(payload),U(failed),Word(cb+16),Word(cb+20)});
        Call(0xafe380,{0,0,0,0,platform+0x22c});
    }
    void Show() {
        steamcreate::State(Word(platform),Word(platform+4),Word(platform+0x24),
                           WideAt(platform+0x35c),WideAt(platform+0x2b8),WideAt(platform+0x2f8));
    }
};
} // namespace steamcreate32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamcreate32::Prepare();
    return steamcreate::Run<steamcreate32::Original>(argc,argv);
}
