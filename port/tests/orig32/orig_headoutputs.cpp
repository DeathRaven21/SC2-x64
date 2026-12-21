#include "../headoutputs_fixture.h"
#include "targets.h"

static void Inspect(U p,U owners) {
    auto* words=reinterpret_cast<U*>(p);
    // No cube is present. 0xb99510 leaves its unused face index uninitialized.
    Check(!words[1] && !words[6] && words[4] && words[8]);
    Check(Target::At(words[5]+4)==owners && Target::At(words[9]+4)==owners);
    Check(words[10]==~0u && words[11]==~0u && !words[12]);
    Target{words[4]}.Color();
    Target{words[8]}.Depth();
}
static U OutputEntry(U* dev,U i) {
    U a=Call(Target::At(*dev+0x1c),{0,P(dev)},{i});
    Check(a==Call(Target::At(*dev+0x18),{0,P(dev)},{i}));
    return a;
}
static void Apply(U count) {
    U dev9[0xe4/4]{0x13a71d4}, dev10[0x13c/4]{0x13a79b4};
    U heads[limit*0x98/4]{}, swaps[limit]{};
    dev9[0x84/4]=dev10[0x9c/4]=P(heads);
    dev9[0x88/4]=dev10[0xa0/4]=P(heads)+count*0x98;
    dev9[0x9c/4]=P(&d9);
    U first[12]{},second[12]{},depth[12]{},seed[13]{},empty[13]{};
    first[9]=P(surfaces); second[9]=P(surfaces+1); depth[10]=P(surfaces+2);
    seed[4]=P(first); seed[6]=P(second); seed[8]=P(depth);
    Call(0xb9d3f0,{0,P(dev9)},{P(seed)});
    Call(0xb9ee00,{0,0,0,0,P(dev9)});
    Call(0xb9d3f0,{0,P(dev9)},{P(empty)});
    for (U i=0;i<count;++i) {
        U p=OutputEntry(dev9,i);
        Inspect(p,1);
        U* words=reinterpret_cast<U*>(p);
        U bind[13]{};
        bind[4]=words[4]; bind[8]=words[8];
        Call(0xb9d3f0,{0,P(dev9)},{P(bind)});
    }
    Call(0xb9f060,{0,dev9[0xa0/4]},{3});
    std::putchar('|');
    dev10[0xd4/4]=P(&d10);
    for (U i=0;i<count;++i) swaps[i]=P(chains+i);
    dev10[0xbc/4]=P(swaps);
    Call(0xbb3200,{0,0,0,0,P(dev10)});
    for (U i=0;i<count;++i) {
        U p=OutputEntry(dev10,i);
        Inspect(p,i==0 ? 2 : 1);
        U* words=reinterpret_cast<U*>(p);
        U bind[13]{}, temporary[0x13c/4]{0x13a79b4};
        temporary[0xd4/4]=P(&d10);
        bind[4]=words[4]; bind[8]=words[8];
        Call(0xbb2010,{0,P(temporary)},{P(bind)});
    }
    Call(0xb9f060,{0,dev10[0x12c/4]},{3});
    Inspect(P(dev10+1),1);
    Call(0xb999a0,{0,P(dev10+1)});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return RunOutputs(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}
