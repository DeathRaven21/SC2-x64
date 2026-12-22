#include "steam_owner.h"
#include "../steamjoin_fixture.h"

namespace steamjoin32 {
using namespace steamowner32;
using steamjoin::Case;
using gamefinder32::WideAt;
inline U slots[35]{},lobby=P(slots);
inline U __cdecl Matchmaking() { return P(&lobby); }
inline Id __thiscall Join(void*,Id id) { return static_cast<Case*>(t)->Join(id); }
inline Id* __thiscall Owner(void*,Id* out,Id id) {
    *out=static_cast<Case*>(t)->Owner(id);
    return out;
}
inline const char* __thiscall Persona(void*,Id id) {
    static std::string names[2];
    static unsigned n=0;
    auto& result=names[n++&1];
    result=t->Name(id);
    return result.c_str();
}
inline void __stdcall Connect(Id id) { Case::Connect(id); }
inline void __stdcall Fail(Id) { Case::Fail(); }
inline void Prepare() {
    steamowner32::Prepare();
    SetImport(0x10c5b28,reinterpret_cast<void*>(Matchmaking));
    slots[13]=Func(Join);
    slots[14]=Func(Leave);
    slots[34]=Func(Owner);
    friends[7]=Func(Persona);
    HookJump(0xaead10,reinterpret_cast<void*>(Connect));
    HookJump(0xaeae60,reinterpret_cast<void*>(Fail));
}
struct Original : Runtime {
    using Runtime::Runtime;
    bool Join(bool direct,U allow,Id expected,Id id) {
        return Call(0xaffd30,{0,0,0,0,0,platform},
                    {U(direct),allow,U(expected),U(expected>>32),U(id),U(id>>32)})&255;
    }
    void Show() {
        Check((Call(0xb00780)&255) && (Call(0xb007c0,{platform})&255));
        steamjoin::State(Word(platform),Word(platform+4),Word(platform+0x24),
                         WideAt(platform+0x35c),WideAt(platform+0x364),B(platform+0x36c),
                         WideAt(platform+0x2d8),WideAt(platform+0x2f8));
    }
    void Result(U* args,bool fail,Id request) {
        U cb=platform+0x2c8;
        Call(Word(Word(cb)),{0,cb},{P(args),U(fail),U(request),U(request>>32)});
    }
    void Flush() { Call(0xafe380,{0,0,0,0,platform+0x22c}); }
    bool Leave() { return Call(0xb002a0,{0,0,0,0,0,platform})&255; }
};
} // namespace steamjoin32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamjoin32::Prepare();
    return steamjoin::Run<steamjoin32::Original>(argc,argv);
}
