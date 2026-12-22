#include "fresh_script.h"
#include "../armystatus_fixture.h"

namespace armystatus {
struct Owner {
    U* table;
    U strong=2,weak=1,disposed=0,destroyed=0;
    static void __thiscall Dispose(Owner* p) { ++p->disposed; }
    static void __thiscall Destroy(Owner* p) { ++p->destroyed; }
};
static void CheckOwner() {
    U methods[]{0,P(reinterpret_cast<void*>(Owner::Dispose)),P(reinterpret_cast<void*>(Owner::Destroy))};
    Owner owner{methods};
    U link[2]{};
    Call(0x81dec0,{P(link)});
    link[1]=P(&owner);
    Call(0x81dec0,{P(link)});
    Verify(owner.strong==1 && !owner.disposed && !owner.destroyed);
    Call(0x81dec0,{P(link)});
    Verify(!owner.strong && !owner.weak && owner.disposed==1 && owner.destroyed==1);
    owner={methods,1,2};
    Call(0x81dec0,{P(link)});
    Verify(!owner.strong && owner.weak==1 && owner.disposed==1 && !owner.destroyed);
}
static void Play(U sim,const Trial& d) {
    CheckOwner();
    auto& sync=*reinterpret_cast<unsigned char*>(sim+0xaf1);
    Show(sync);
    Run(d.probe);
    for (U i=0;i<d.count;++i) Show(Word(Word(Word(sim+0x938)+4*i)+0x1e8)&255);
    Show(sync);
    sync=false;
    Verify(Call(0x898780,{attached})==0);
    Show(sync);
    Run(d.Selection());
    Show(Word(sim+0xaf8));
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
    flags[1]=0;flags[2]=1;flags[3]=0;
    Call(0x87e800,{sim});
    trace();
    flags[0]=flags[1]=0;
    Call(0x89d930,{sim});
    Call(0x89d940,{sim});
    Call(0x89d950,{sim,U(-17)});
    trace();
    Show(Word(sim+0xaf8));
}
} // namespace armystatus

int main(int argc,char** argv) {
    return freshscript::Cases<armystatus::Trial>(argc,argv,
        {0x107ddf0,0x107de00,0x107ff60,0x10804f0,0x1080500,0x1080510,0x1080520,0x1080530},armystatus::Play);
}
