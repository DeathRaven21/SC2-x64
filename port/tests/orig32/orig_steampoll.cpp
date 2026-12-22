#include "steam_owner.h"
#include "../steampoll_fixture.h"

namespace steampoll {
using bvser32::Word;
inline Case current{};
inline U platform=0;
inline void __cdecl Offer() { std::printf(" offer"); }
inline void __cdecl Select() { std::printf(" select"); }
inline void __cdecl Join() { std::printf(" join"); }
inline void __stdcall Notice(U owner,U session,U event) {
    Check(owner==platform);
    Case::Notice(event,!!session);
}
inline U __stdcall Read(U) { std::printf(" read");return current.readable(); }
inline void __thiscall Publish(U,U owner) { Check(owner==platform);std::printf(" publish"); }
inline void __cdecl Release() { std::printf(" release"); }
inline double __cdecl Elapsed() { return current.total(); }
inline void __cdecl Log(const char* msg) {
    Check(!std::strcmp(msg,"Unable to create a quickmatch lobby"));
    std::printf(" quickfailure");
}
inline void __cdecl Clear() { std::printf(" clear"); }
inline void __stdcall Found(U f) { Check(f==0xb00780); }
inline void __stdcall Done(U f) { Check(f==0xb03ca0); }
inline void __stdcall Text(U finder,U key,U value) {
    Check(finder==platform+0x530);
    Case::Text(reinterpret_cast<const char*>(key),reinterpret_cast<const char*>(value));
    Call(0xefe003,{},{key});
    Call(0xefe003,{},{value});
}
inline void __thiscall Number(U finder,U key,int n,int op) {
    Check(finder==platform+0x530);
    Case::Number(reinterpret_cast<const char*>(key),n,op);
    Call(0xefe003,{},{key});
}
inline void __thiscall Search(U finder,U flags,U distance) {
    Check(finder==platform+0x530);
    Case::Find(flags,distance);
}
inline U __cdecl Metadata() {
    static U data[10]{},head[8]{},node[8]{};
    data[8]=P(head);data[9]=1;
    head[0]=head[1]=head[2]=P(node);
    head[7]=0x101;
    node[0]=node[1]=node[2]=P(head);
    node[3]=1;node[4]=2500;node[5]=P("Alpha");node[7]=1;
    return P(data);
}
inline void Prepare() {
    asyncnetwork32::Prepare();
    for (U entry:{0xb00a60,0xb00ae0}) HookJump(entry,reinterpret_cast<void*>(Offer));
    for (U entry:{0xb00b60,0xb00d00}) HookJump(entry,reinterpret_cast<void*>(Select));
    for (U entry:{0xb00e60,0xb01080}) HookJump(entry,reinterpret_cast<void*>(Join));
    HookJump(0xb00840,reinterpret_cast<void*>(Notice));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xaeea40,reinterpret_cast<void*>(Read));
    HookJump(0xb019b0,reinterpret_cast<void*>(Publish));
    HookJump(0xaeebc0,reinterpret_cast<void*>(Release));
    HookJump(0x4cfbb0,reinterpret_cast<void*>(Elapsed));
    HookJump(0xafa5d0,reinterpret_cast<void*>(Found));
    HookJump(0xafa640,reinterpret_cast<void*>(Done));
    HookJump(0xaf9eb0,reinterpret_cast<void*>(Clear));
    HookJump(0xafa1d0,reinterpret_cast<void*>(Text));
    HookJump(0xafa3a0,reinterpret_cast<void*>(Number));
    HookJump(0xaf9f30,reinterpret_cast<void*>(Search));
    HookJump(0xabe930,reinterpret_cast<void*>(Metadata));
}
struct Original {
    Case c;
    explicit Original(Case data):c(data) {}
    void Exercise() {
        current=c;
        U object[0x660/4]{},session[0x4a0/4]{},stats[8]{},entries[181*7]{};
        platform=P(object);
        Word(platform)=c.state();
        Word(platform+4)=c.kind();
        Word(platform+0x20)=19;
        Word(platform+0x24)=c.progress();
        Word(platform+0x28)=(c.progress()==13);
        Word(platform+0x2c)=Bits(c.oldTime());
        Word(platform+0x38)=Bits(c.range());
        Word(platform+0x1f8)=c.ladder();
        Word(platform+0x204)=c.previous();
        Word(platform+0x510)=c.lobbyType();
        Word(platform+0x515)=c.multiplayer();
        Word(platform+0x527)=c.dlc();
        stats[4]=P(entries);stats[6]=1;
        for (U n:{101u,178u}) entries[n*7+4]=Bits(c.rating(n));
        entries[177*7+3]=31;
        Word(platform+0x654)=P(stats);
        session[0x49c/4]=c.rounds();
        Word(0x18ca63c)=c.hasSession()?P(session):0;
        Word(0x18f2088)=c.manager()?P(session):0;
        Call(0xb0b200,{0,platform},{Bits(c.seconds())});
        Word(0x18ca63c)=Word(0x18f2088)=0;
        float elapsed;
        std::memcpy(&elapsed,object+0x2c/4,4);
        Case::Result(Word(platform),Word(platform+4),Word(platform+0x24),Word(platform+0x28)!=0,
                     elapsed,Word(platform+0x20),Word(platform+0x204),entries[177*7+3]);
    }
};
} // namespace steampoll
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steampoll::Prepare();
    return steampoll::Run<steampoll::Original>(argc,argv);
}
