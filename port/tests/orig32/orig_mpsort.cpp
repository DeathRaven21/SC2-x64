#include "frontend_scene.h"
#include "../mpsort_fixture.h"

namespace mpsort {
using frontend32::Word;
using frontend32::Byte;
constexpr U width=0x94/4;
static U& Counter(U table,U j) {
    stats32::Text key{};
    stats32::Init(key,counters[j]);
    U addr=Call(0x513ee0,{0,P(&key)},{table});
    stats32::Take(key);
    return Word(addr);
}
static void Play(Trial t) {
    U a[width]{},args[3+width]{},source[3]{};
    U x=P(a),b=P(args)+(t.Heap()?12:8);
    Call(0xca5120,{},{x});
    Word(x)=t.Slot();Byte(x+0x20)=t.Flag();Word(x+0x24)=t.Color();
    constexpr U offsets[]{4,0x28,0x44};
    for (int j=0;j<3;++j) {
        auto s=t.Name(j);
        Call(0x405770,{0,x+offsets[j]},{P(s.c_str()),U(s.size())});
    }
    Word(x+0x60)=t.Army();Word(x+0x64)=t.Score();Word(x+0x68)=t.Team();Word(x+0x6c)=P(source);
    for (U j=0;j<3;++j) if (t.Detail(j)) Counter(x+0x70+12*j,j)=t.Value(j);
    Check(Call(0xca7420,{},{b,x})==b);
    Call(0xca5880,{},{x});
    auto text=[&](U j) { return reinterpret_cast<stats32::Text*>(b+offsets[j])->c_str(); };
    Dump(Word(b),text(0),Byte(b+0x20),Word(b+0x24),text(1),text(2),int(Word(b+0x60)),
         Word(b+0x64),int(Word(b+0x68)),Word(b+0x6c)==P(source));
    for (U j=0;j<3;++j) {
        U table=b+0x70+12*j;
        Check(Word(table+8)==t.Detail(j));
        if (t.Detail(j)) std::printf(" %08x",Counter(table,j));
    }
    U rows[maxRows][width]{},order[maxRows]{};
    for (U j=0;j<maxRows;++j) {
        rows[j][0x64/4]=t.Key(j);
        order[j]=P(rows[j]);
    }
    std::printf(" %u%u",Call(0xca5630,{b,P(rows)}),Call(0xca5630,{P(rows),b}));
    args[0]=P(order);args[1]=P(order+t.Count());
    Regs regs{};
    // Both entries own and destroy the by-value copy passed in args.
    call_orig(t.Heap()?0xcb1050:0xcb0980,&regs,args,(t.Heap()?3:2)+width);
    for (U j=0;j<t.Count();++j) std::printf(" %u",(order[j]-P(rows))/0x94);
}
} // namespace mpsort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return mpsort::Run(argc,argv,mpsort::Play);
}
