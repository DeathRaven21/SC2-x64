#include "simstaging_original.h"

namespace staging {
struct Client : Platform {
    using Platform::Platform;
    void Prepare(Approach mode,U i) {
        Configure(false);
        auto& parent=drive.command[0];
        parent.unit=u;parent.sim=s;
        for (U target:{U(0),v}) Check(!Call(0x6cc710,{0,0,0,0,0,target},{P(&parent)}));
        Install();
        if (mode!=Unreserved) Check(Call(0x6a5290,{0,p},{u,i%4})&255);
        if (mode!=Delayed) Pending();
        Word(v+0x318)|=0x100;
        if (mode==Submerged) Word(v+0x154)=2;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        Word(c+0x98)=25;Word(c+0x128)=u+12;
        Check(!Call(0x6d3f30,{},{P(&parent),u,c}));
        Check(Word(u+0x31c)&8);
    }
    void Update(Approach mode,U frame) {
        if (frame==8) Pending();
        if (frame==(mode==Busy?33u:9u)) Call(0x6a5b80,{0,p});
        if (mode==Cancelled && frame==5) Word(v+0x318)&=~0x100;
        if (Loaded() && mode==Follow && !queued) {
            queued=true;
            entries[0]=c+4;entries[2]=P(later)+4;
            queue[0][4]=P(entries);queue[0][5]=P(entries+4);
            Word(guest+0x19c)=P(drive.bp);Word(guest+0x1ac)=s;
            Byte(guest+0x9af)=1;Word(guest+0x31c)=8;
            Word(c+0x118)=guest+8;Word(c+0x104)=c+0x11c;
        }
        if (queued && (Word(u+0x31c)&2)) Word(guest+0x31c)=0;
        Show(Word(u+0x31c));Show(Word(Word(u+0x758)+0x5c));
    }
    void Finish() {
        Show(drive.command[0].result);Show(Word(u+0x31c));
        Show(Word(Word(u+0x758)+0x5c));
        queue[0][4]=queue[0][5]=0;
    }
};
} // namespace staging

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220,0x1074bb0,0x1071420}) Call(f);
    simdrive::Setup(true);
    std::uint32_t blank[0x3c/4]{};
    staging::Check(Call(0x6cc2f0,{0,0,0,0,P(blank)})==P(blank));
    for (unsigned i=0x30;i<=0x38;i+=4) staging::Check(blank[i/4]==0);
    Call(0x6d3e00,{},{P(blank)});
    int result=staging::Run<staging::Client>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
