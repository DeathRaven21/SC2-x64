#include "script_state.h"
#include "statvalues.h"
#include "../worldmode_fixture.h"

int main(int argc,char** argv) {
    using namespace worldmode;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    script32::State ui;
    U controller[16]{};
    auto word=[](U at)->U& { return *reinterpret_cast<U*>(at); };
    controller[0x30/4]=P(ui.wrapper);
    word(0x18ca5d0)=P(controller);
    if (ui.Run(setup)) return 3;
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        U current[12]{},copy[12]{};
        Call(0xa3c5a0,{},{P(current)});
        Call(0xa3c7c0,{0,0,0,0,0,P(copy)},{P(current)});
        Call(0xa3c820,{},{P(current)});
        Call(0x9ef9f0,{0,0,0,0,P(current)});
        Call(0xa3c820,{},{P(copy)});
        Call(0x9ef9f0,{0,0,0,0,P(copy)});
        if (i&1) Call(0xa3dd70);
        if (ui.Top()) return 4;
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)}));
        if (!text) return 5;
        std::puts(text);
        Call(0x426690,{},{ui.Get(),1});
    }
    // The saved image cannot unwind exceptions through the host. Check
    // each descriptor and invoke the original catch continuation directly.
    auto check=[&](U info,U handler,U continuation) {
        U block=word(info+16),entry=word(block+16);
        return word(info)==0x19930522 && word(info+12)==1 && word(block+12)==1 &&
               word(entry)==9 && word(entry+4)==0x151cc68 && word(entry+12)==handler &&
               Call(handler)==continuation;
    };
    if (!check(0x145a58c,0xa3c797,0xa3c79d) || !check(0x144ef30,0xa3c9a7,0xa3c996) ||
        !check(0x144ecf8,0xa3deb8,0xa3dea7)) return 6;
    word(0x18ca5d0)=0;
}
