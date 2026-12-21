#include "fresh_script.h"
#include "../armystatus_fixture.h"

namespace armystatus {
static void Play(U sim,const Trial& d) {
    auto& sync=*reinterpret_cast<unsigned char*>(sim+0xaf1);
    Show(sync);
    Run(d.probe);
    for (U i=0;i<d.count;++i) Show(Word(Word(Word(sim+0x938)+4*i)+0x1e8)&255);
    Show(sync);
    sync=false;
    Verify(Call(0x898780,{attached})==0);
    Show(sync);
    auto* flags=reinterpret_cast<unsigned char*>(sim+0xaf0);
    auto& stop=*reinterpret_cast<unsigned char*>(sim+0x8fc);
    auto trace=[&] {
        for (U j=0;j<4;++j) Show(flags[j]);
        Show(stop);Show(*reinterpret_cast<unsigned char*>(sim+0x8fd));
    };
    for (U j=0;j<4;++j) flags[j]=(d.flags>>j)&1;
    stop=(d.flags>>4)&1;
    Run(d.Requests());trace();
    for (U entry:{0x898580,0x898630,0x8986e0,0x87f230}) {
        Verify(!Call(entry,{attached}));
        trace();
    }
}
} // namespace armystatus

int main(int argc,char** argv) {
    return freshscript::Cases<armystatus::Trial>(argc,argv,
        {0x820fd0,0x8210b0,0x107ff60,0x1080500,0x1080510,0x1080520,0x898720},armystatus::Play);
}
