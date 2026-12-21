#include "blueprint_types.h"
#include "taskcounts.h"
#include "unit_runtime.h"

int main(int argc,char** argv) {
    using namespace bvser32;
    using bptest::Check;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Redirect();
    taskcounts32::Prepare();
    unit32::RegisterUnits();
    Call(0x107d6f0);
    Call(0xb661b0);
    auto type=bptest::Describe(0x15586fc,0x2f0),base=Lookup(0x1543018);
    for (int i=argc>1?std::atoi(argv[1]):128;i>0;--i) {
        U prop[0x2f0/4]{0x137bf74},bp[0x1f0/4]{};
        prop[0x34/4]=0x137c02c;
        auto e=P(prop);
        bptest::CheckObject(e,type);
        U ref[]{e,type},cast[2]{};
        Call(0xb5ca20,{},{P(cast),P(ref),base});
        Check(cast[0]==e && cast[1]==base);
        Check(Call(Slot(e,6),{0,e})==e && !Call(Slot(e,5),{0,e}) && !(Call(Slot(e,19),{0,e})&255));
        float scale=float((i*41)%127-31)*.0625f;
        std::memcpy(bp+0x1b4/4,&scale,sizeof scale);
        prop[0x194/4]=P(bp);
        Check(Call(0x806c20,{e})==P(bp));
        using Scale=float(__thiscall*)(void*);
        std::printf("%d\n",int(reinterpret_cast<Scale>(Slot(e,17))(prop)*16.f));
    }
    bptest::ReleaseType(type);
    Call(0x10af870);
    Check(!Word(type+0x2c) && !Word(type+0x3c));
}
