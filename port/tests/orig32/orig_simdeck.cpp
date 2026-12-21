#include "simload_original.h"
#include "../simdeck_fixture.h"

namespace simdeck {
struct Client : World {
    using World::World;
    U task=0,brain[64]{},army[2]{P(armyVT),P(brain)};
    static U __thiscall Brain(U self) { return Word(self+4); }
    void Prepare(Trip trip,U i) {
        Call(0x4fb060,{},{P(brain)});
        if (trip==Full) {
            scripttask32::Attach(vm,P(brain),"brain");
            armyVT[7]=P(reinterpret_cast<void*>(Brain));
            Word(u+0x1b0)=P(army);Call(0x6a6710,{0,p},{2});
        }
        auto& parent=drive.command[0];
        parent.unit=u;parent.sim=s;
        drive.bp[0xb4/4]=Bits(1);
        std::memcpy(&Word(v+0x1b4),&Word(v+0xa0),28);
        Word(v+0x1c8)=Bits(1.f+.125f*(i%11));
        Byte(u+0x9af)=trip==Long;
        if (trip==Refuel || trip==GoingUp) Word(u+0x318)|=0x80000000;
        else Word(v+0x318)|=0x100;
        if (trip==GoingUp) Word(v+0x318)|=0x800;
        Word(p+0x28)=i%4;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        Check(!Call(0x6d1b30,{},{P(&parent)}));
        task=Call(0x6d1b30,{0,0,0,0,v},{P(&parent)});
        Check(task && Word(u+0x78c)==v+12 && Byte(u+0x9b2));
    }
    void Inspect(Trip trip,U frame) {
        if (trip==Interrupted && frame==5) Word(v+0x318)&=~0x100;
        if (trip==Wait && Word(task+0x24)==2) Word(v+0x154)=frame<200?4:1;
        Show(Word(task+0x24));Show(Word(Word(u+0x758)+0x88));Show(Word(Word(u+0x758)+0x5c));
        if (frame==1) for (U off=0x3c;off<0x68;off+=4) Show(Word(task+off));
    }
    void Abort() { Call(0x660680,{0,Word(u+0x858)},{1}); }
    void Finish() {
        Show(drive.command[0].result);Show(Word(Word(u+0x758)+0x88));Show(Word(Word(u+0x758)+0x5c));
        Show(Word(u+0x78c)!=0);Show(Word(p+0x30));
        Call(0x4fb400,{},{P(brain)});
    }
};
} // namespace simdeck

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220,0x1074bb0,0x1071420,0x1071aa0}) Call(f);
    simdrive::Setup(true);
    std::uint32_t blank[0x68/4]{};
    simdeck::Check(Call(0x6d11e0,{0,0,0,0,P(blank)})==P(blank));
    for (unsigned i=0x30;i<0x68;i+=4) simdeck::Check(blank[i/4]==0);
    Call(0x6d3e00,{},{P(blank)});
    int result=simdeck::Run<simdeck::Client>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
