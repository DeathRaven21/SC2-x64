#include "simload_original.h"
#include "../simlandload_fixture.h"

namespace simlandload {
struct Client : World {
    using World::World;
    U collision[8]{};
    void Prepare(Scenario which,U index,float height) {
        drive.bp[0xb4/4]=Bits(height);
        if (which!=NoSlot) Check(Call(0x6a5290,{0,p},{u,index})&255);
        if (which==Hull || which==MissingHull) Byte(P(drive.bp)+0xdc)=2;
        if (which==Hull) {
            float sphere[]{0,0,0,height},offset[3]{};
            std::memcpy(sphere,reinterpret_cast<void*>(v+0xb0),12);
            Call(0x531110,{0,P(sphere),P(offset)},{P(collision)});
            spatial.Add(v+8,0x100);
            Word(v+0x1dc)=P(collision);
            Call(Word(*collision),{0,P(collision)},{v+0x254});
        }
        if (which==Blocked) {
            int rect[]{0,0,w,h};
            Call(0x83bf90,{0,P(rect),0,0,0,grid},{1});
        }
    }
    void Finish() {
        for (U off=0x8b4;off<=0x8c0;off+=4) Check(!Word(u+off));
        Check(!(Word(u+0x318)&0x100080));
        Show(drive.command[0].result);
        if (Word(v+0x1dc)) {
            spatial.Remove(v+8);
            Word(v+0x1dc)=0;
        }
    }
    void Inspect(Scenario which) {
        for (U off=0x8b4;off<=0x8c0;off+=4) Show(Word(u+off));
        if (Word(u+0x318)&0x100000) {
            for (U off:{0xb4,0xa0,0xa4,0xa8,0xac}) Show(Word(u+off));
            if (which==Interrupted) Word(v+0x318)&=~0x100;
        }
    }
};
} // namespace simlandload

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220,0x1074bb0,0x1071420}) Call(f);
    simdrive::Setup(true);
    for (std::int16_t x:{-32768,-1,0,32767}) for (std::int16_t z:{-32768,-1,0,32767}) {
        std::int16_t cell[]{x,z};
        simlandload::Check((Call(0x6ced60,{P(cell)})&255)==(x!=-32768 && z!=-32768));
    }
    std::uint32_t blank[0x78/4]{};
    simlandload::Check(Call(0x6caa60,{0,0,0,0,P(blank)})==P(blank));
    for (unsigned i=0x30;i<0x78;i+=4)
        simlandload::Check(blank[i/4]==(i==0x3c || i==0x58?simlandload::Bits(1):0));
    Call(0x6d3e00,{},{P(blank)});
    int result=simlandload::Run<simlandload::Client>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
