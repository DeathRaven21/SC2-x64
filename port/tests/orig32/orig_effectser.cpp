#include "effectbp.h"
#include "../blueprint_catalog.h"

static uint32_t MakeEffect(uint32_t t,rules32::Rules& rules) {
    auto item=fx32::Make(t);
    bvser32::Word(item+4)=P(&rules);
    return item;
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fx32::Register();
    for (uint32_t a:{0x10688c0,0x10688f0,0x1068930,0x1068960,0x10689a0,0x10689d0,0xb661b0}) Call(a);
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    unsigned slots[]{0x4c,0x58,0x54};
    for (int i=0;i<3;++i) {
        catalogtest::Driver driver(fx32::types[i],slots[i],MakeEffect);
        catalogtest::Run(driver,n,true,"effectser32.tmp");
    }
    for (uint32_t a:{0x109e990,0x109e960,0x109e930,0x109e900,0x109e8d0,0x109e8a0}) Call(a);
    fx32::Shutdown();
}
