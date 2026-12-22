#include "classic_locale.h"
#include "bvser.h"
#include "../userglobals_fixture.h"

namespace userglobals {
using bvser32::Word;
struct Original {
    void Categories() {
        for (U i=0;i<5;++i) {
            Call(0x108d8f0+i*16);
            auto p=Word(0x18f0b04+i*4);
            if (p==0x1688114 && Word(p)==0x1331c7c) std::putchar('S');
            else if (p==0x168811c && Word(p)==0x1331ca8) std::putchar('G');
            else std::abort();
        }
        std::puts("");
    }
    U Initialize(U group,U index,U initial) {
        static constexpr U base[]{0x108d980,0x108d9e0,0x108dde0};
        static constexpr U slots[][5]{
            {0x18f0b1c,0x18f0b24,0x152aed8,0x152aee0,0x152aee8},
            {0x18f0b2c,0x18f0b34,0x152aef0,0x152aef8,0x152af00},
            {0x18f0ed4,0x18f0edc,0x152af88,0x152af90,0x152af98}
        };
        U slot=slots[group][index];
        U& value=Word(slot);
        if (!seen[group][index]) {
            seen[group][index]=true;
            if (value!=initial) std::abort();
        }
        auto adjacent=Word(slot+4);
        value=initial;
        Call(base[group]+(index?index+1:0)*16);
        if (Word(slot+4)!=adjacent) std::abort();
        return value;
    }
    bool seen[3][5]{};
};
} // namespace userglobals

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return userglobals::Run<userglobals::Original>(argc,argv);
}
