#include "orig32.h"
#include "../query_fixture.h"

static bool Apply(const QueryContext& c,U* p,U n,bool flush,bool reset) {
    U d[0xe4/4]{0x13a71d4};
    d[0x9c/4]=P(&device);
    U ref[2]{1,1};
    Call(0xbb1540,{0,P(d)},{P(ref),P(&c)});
    Check(!ref[0] && !ref[1]);
    Call(0xb9c920,{0,P(d)},{P(ref),P(&c)});
    Check(ref[0] && ref[1] && reinterpret_cast<U*>(ref[1])[1]==1);
    Check(reinterpret_cast<U*>(ref[0])[1]==P(&c));
    Check(Call(0xbaad20,{ref[0]})==(supported ? P(&handle) : 0));
    Regs q{0,ref[0]};
    Call(0xbaaca0,q);
    Call(0xbaacc0,q);
    bool ok=Call(0xbaace0,q,{P(p),n,U(flush)})&255;
    if (reset) {
        Call(0xbaac80,{0,0,0,0,ref[0]});
        Check(!Call(0xbaad20,{ref[0]}));
        Call(0xbaaca0,q);
        Call(0xbaacc0,q);
        Check(!(Call(0xbaace0,q,{P(p),n,U(flush)})&255));
    }
    Call(0xb99aa0,{P(ref)});
    return ok;
}
#include "../query_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
