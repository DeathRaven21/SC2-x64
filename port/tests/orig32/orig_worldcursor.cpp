#include "script_state.h"
#include "statvalues.h"
#include "../worldcursor_fixture.h"

int main(int argc,char** argv) {
    using namespace worldcursor;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    script32::State ui;
    U controller[16]{};
    auto word=[](U at)->U& { return *reinterpret_cast<U*>(at); };
    controller[0x30/4]=P(ui.wrapper);
    word(0x18ca5d0)=P(controller);
    if (ui.Run(setup)) return 3;
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        Plan p(i);
        U bits;
        std::memcpy(&bits,&p.seconds,sizeof(bits));
        Call(0xa3dbe0,{},{P(p.xy),P(p.text),p.color,bits,p.centered});
        if (ui.Top()) return 4;
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)}));
        if (!text) return 5;
        std::puts(text);
        Call(0x426690,{},{ui.Get(),1});
    }
    // Check the original continuation separately from the host Lua failure.
    U info=0x144ed68,block=word(info+16),entry=word(block+16);
    if (word(info)!=0x19930522 || word(info+12)!=1 || word(block+12)!=1 ||
        word(entry)!=9 || word(entry+4)!=0x151cc68 || word(entry+12)!=0xa3dd5b ||
        Call(0xa3dd5b)!=0xa3dd4a) return 6;
    word(0x18ca5d0)=0;
}
