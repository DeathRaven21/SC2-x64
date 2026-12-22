#include "gsm_game.h"
#include "../gsmlink_fixture.h"
#include <windows.h>

namespace gsmlink {
using bvser32::Word;
constexpr U base=0x18f2060;
static unsigned char& B(U addr) { return *reinterpret_cast<unsigned char*>(addr); }
static void __stdcall Close(U mode) { std::printf(" c%u%u",mode,unsigned(Word(base+0x28)!=0)); }
static void __cdecl Reset() { Word(base+0x28)=0;std::printf(" r0"); }
struct Original {
    U managers[2]{};
    explicit Original(U i) {
        for (U j=0;j<2;++j) {
            gsmgame::Record g;
            U addr=P(&g);
            gsmgame::PlayerPair pair{0,{}};
            Word(P(&pair.data)+16)=32+j;
            B(P(&pair.data)+43)=bool(i&(1u<<j));
            B(addr+0x25)=1;
            U result[2]{};
            Check(Call(0xadd560,{addr+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
            managers[j]=Call(0xad5420,{},{addr,32+j});
            Check(managers[j]);
        }
    }
    ~Original() {
        for (U s:{managers[1],managers[0]}) Call(bvser32::Slot(s,2),{0,s},{1});
        Check(!Word(base+0x28));
    }
    bool Act(U action,U slot) {
        U s=managers[slot];
        switch (action) {
            case 0: case 1: case 2: return Call(0xaea750,{},{s})&255;
            case 3: return Call(0xaeaa70,{},{s})&255;
            case 4: return Call(0xad6d80,{0,s})&255;
            case 5: return Call(0xad8070,{0,0,0,0,s})&255;
            case 6: Call(0xad72d0,{0,s});return true;
            case 7: Call(0xadb7e0,{0,s});return true;
            case 8: return Call(0xaea870,{})&255;
            case 9: return Call(0xaea750,{},{0})&255;
            default: return Call(0xaeaa70,{},{0})&255;
        }
    }
    void Show() {
        std::printf(" %u",Call(0xaea7f0,{0,0,0,0,base})&255);
        for (U s:managers) {
            std::printf(" %u.%d.%u%u%u.%u.%u",Call(0xaea870,{0,0,0,0,s})&255,
                        int(Word(s+0x29c)),B(s+0x298),Call(0xad73c0,{0,s})&255,
                        B(s+0x1cd),Word(s+0x38),B(s+0x3d));
        }
    }
};
} // namespace gsmlink
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xaea910,reinterpret_cast<void*>(gsmlink::Close));
    HookJump(0xaea9c0,reinterpret_cast<void*>(gsmlink::Reset));
    return gsmlink::Run<gsmlink::Original>(argc,argv);
}
