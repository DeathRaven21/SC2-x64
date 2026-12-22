#include "skirm_resource.h"
#include "army_console.h"
#include "classic_locale.h"
#include "../resdraw_fixture.h"

namespace resdraw {
static void __cdecl IgnoreLog(const char*,...) {}
struct Original : skirmres::Original {
    U display[0xb70/4]{},brain[0xf8/4]{},table[2]{},army[2]{P(table),P(display)};
    static U __thiscall GetSim(U* p) { return p[1]; }
    Original() {
        table[1]=P(reinterpret_cast<void*>(GetSim));
        brain[0x34/4]=P(army);
    }
    ~Original() { armyconsole32::FreeCanvas(P(display)); }
    void Draw() { Call(0x955d60,{},{m,P(brain)}); }
    void Dump() {
        U q=display[0x9bc/4];
        Check(q && !sim[0x9bc/4]);
        for (U p=Word(q+0x34);p<Word(q+0x38);p+=44) {
            auto* text=reinterpret_cast<const char*>(Word(p+32)<16 ? p+12:Word(p+12));
            Text(Word(p),Word(p+4),text,Word(p+36),Word(p+40));
        }
    }
};
} // namespace resdraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(resdraw::IgnoreLog));
    for (unsigned f:{0xb5d550,0x1084240,0x1084260,0xb661b0}) Call(f);
    return resdraw::Cases<resdraw::Original>(argc,argv);
}
