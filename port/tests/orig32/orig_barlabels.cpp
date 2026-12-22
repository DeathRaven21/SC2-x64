#include "bar_font.h"

namespace barlabels {
static U cleanup,deletions;
static int __cdecl RegisterCleanup(U fn) { cleanup=fn;return 0; }
static void __thiscall DeleteFont(U* font,U freeObject) {
    if (font!=face || face[1] || freeObject!=1) std::abort();
    ++deletions;
}
static void TestOwner() {
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterCleanup));
    Call(0x108c4d0);
    if (cleanup!=0x10bd650 || Word(0x18eff78)) std::abort();
    Call(cleanup);
    U vt=P(reinterpret_cast<void*>(DeleteFont));
    face[0]=P(&vt);
    face[1]=2;
    Word(0x18eff78)=P(face);
    Call(cleanup);
    if (Word(0x18eff78) || face[1]!=1 || deletions) std::abort();
    Word(0x18eff78)=P(face);
    Call(cleanup);
    if (Word(0x18eff78) || face[1] || deletions!=1) std::abort();
    face[0]=0;
}

static void Check(const Sample& s) {
    U raw[0x700/4]{},bp[0x200/4]{},record[13]{},state[9]{},camera[0x564/4]{};
    U nodes[4][11]{};
    // The set is already sorted. A right-linked tree with a sentinel
    // exercises the original in-order walk and trailing space assembly.
    U head=P(nodes[3]);
    *reinterpret_cast<unsigned char*>(head+0x29)=1;
    nodes[3][0]=s.groupCount ? P(nodes[0]) : head;
    for (U i=0;i<s.groupCount;++i) {
        nodes[i][0]=head;
        nodes[i][1]=i?P(nodes[i-1]):head;
        nodes[i][2]=i+1<s.groupCount?P(nodes[i+1]):head;
        String(P(nodes[i])+12,keys[i]);
    }
    raw[0]=0x13a094c;
    raw[0x690/4]=head;
    raw[0x694/4]=s.groupCount;
    String(P(raw)+0x2a0,s.primary);
    String(P(raw)+0x2bc,s.secondary);
    String(0x152aa60,s.face);
    Word(0x15266d8)=s.fontSize;
    Word(0x15266d4)=s.customColor;
    Word(0x15266e0)=s.groupColor;
    Word(0x15266cc)=Bits(s.extra);
    *reinterpret_cast<bool*>(0x15266d3)=s.custom;
    *reinterpret_cast<bool*>(0x15266dc)=s.groups;
    Word(0x18eff78)=0;
    bp[0x100/4]=Bits(s.offset);
    record[0]=P(raw);record[1]=P(bp);
    std::memcpy(record+2,&s.position,12);
    for (U j=0;j<4;++j) camera[0x9c/4+5*j]=Bits(1.f);
    state[2]=Bits(1280.f);
    state[3]=Bits(720.f);
    state[5]=P(&dummy);
    state[6]=P(camera);
    U name[2]{},group[2]{};
    Call(0xa61560,{0,P(s.anchor)},{P(name),P(record),P(state),s.hide});
    Print(name[0]);Print(name[1]);
    auto anchor=name[0]==0x7fc00000 || name[1]==0x7fc00000 ? P(s.anchor) : P(name);
    Call(0xa618f0,{},{P(group),P(record),P(state),anchor,s.hide});
    Print(group[0]);Print(group[1]);
}
} // namespace barlabels

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    barlabels::Install();
    barlabels::TestOwner();
    return barlabels::Run(argc,argv,barlabels::Check);
}
