#include "../transfer_fixture.h"
#include "orig32.h"

static U dev9[0xe4/4]{0x13a71d4},dev10[0x13c/4]{0x13a79b4};
static void Apply(const RECT* from,const RECT* to,bool linear,bool useTarget,U w,U h,U f,U levels,U mode) {
    U a[0x74/4]{0x13a7794},b[0x74/4]{0x13a7794};
    U c[0x30/4]{0x13a775c},d[0x30/4]{0x13a775c};
    U pa=P(a),pb=P(b),pc=P(c),pd=P(d);
    a[0x38/4]=b[0x38/4]=1;
    a[0x58/4]=P(&a9); b[0x58/4]=P(&b9);
    c[0x24/4]=P(&sa); d[0x24/4]=P(&sb);
    Regs x{0,P(dev9)}, y{0,P(dev10)};
    Call(0xb9c990,x,{P(&pa),P(&pb),P(from),P(to)});
    Call(0xb9ca90,x,{P(&pc),P(&pd),P(from),P(to),U(linear)});
    Call(0xb9cae0,x,{P(&pc),P(&pb)});
    Call(0xb9cb60,x,{P(&pa),P(&pb)});
    a[0]=b[0]=0x13a7ca0;
    c[0]=d[0]=0x13a7c88;
    Call(0xb99cf0,{P(a+1)});
    Call(0xb99cf0,{P(b+1)});
    a[0x4c/4]=c[2]=w; a[0x50/4]=c[3]=h; a[0x40/4]=c[4]=f;
    b[0x4c/4]=d[2]=w+(mode==1); b[0x50/4]=d[3]=h+(mode==2);
    b[0x40/4]=d[4]=f+(mode==3); b[0x44/4]=levels;
    a[0x58/4]=c[0x24/4]=P(&a10); b[0x58/4]=d[0x24/4]=P(&b10);
    c[0x2c/4]=P(&view); d[0x28/4]=useTarget ? P(&target) : 0;
    Call(0xbb1560,y,{P(&pa),P(&pb),P(from),P(to)});
    Call(0xbb1810,y,{P(&pc),P(&pd),P(from),P(to),U(linear)});
    Call(0xbb19b0,y,{P(&pc),P(&pb)});
    Call(0xbb19e0,y,{P(&pa),P(&pb)});
    // The original restores the two views but omits the matching releases.
    Check(savedRefs==(mode ? 2u : 0u));
    savedRefs=0;
    Call(0xb99e50,{0,P(a+1)});
    Call(0xb99e50,{0,P(b+1)});
}
#include "../transfer_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5a20,(void*)Load);
    SetImport(0x10c5a38,(void*)Filter);
    dev9[0x9c/4]=P(&d9);
    dev10[0xd4/4]=P(&d10);
    dev10[0x48/4]=P((void*)Create);
    dev10[0x50/4]=P((void*)Decode);
    dev10[0x58/4]=P((void*)Encode);
    dev10[0xdc/4]=P(&effect);
    dev10[0xe0/4]=P(&technique);
    dev10[0xe4/4]=P(&vb);
    dev10[0xe8/4]=P(&layout);
    return Run(argc>1 ? std::atoi(argv[1]) : 10);
}
