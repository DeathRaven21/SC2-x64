#include "army_create.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace armycreate;
    Register();
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) {
        Sample d(i);
        World w(d);
        U copy[3]{},it{};
        Require(Call(0x80e110,{P(w.rules.catalog),0,0,0,P(copy)})==P(copy));
        Show(copy[2]);
        Call(0x5c0210,{0,0,0,0,P(copy),P(&it)},{bvser32::Word(copy[1]),copy[1]});
        Call(0xbbc8a0,{},{copy[1]});
        Launch command(d.mask);
        U a=Call(0x80be40,{},{w.sim,d.index,P(command.data),P(w.setup),P(w.options),U(d.focus)});
        w.list[d.index]=a;
        w.Trace(a);
        Call(0x80bff0,{0,a},{1});
        Require(!taskcounts32::Count(0x632a40) && !taskcounts32::Count(0x8497c0));
    }
    Call(0x109b920);
}
