#include "hud_tooltip.h"
#include "../hudtipplace_fixture.h"

namespace hudtipplace {
using frontend32::Word;
using frontend32::Byte;
constexpr U layer=0x18f3aa8;
static U windows;
static U __thiscall Handle(U) { return 0x1234; }
static int __stdcall Window(U handle,int* rect) {
    Check(handle==0x1234);
    Trial t{hudtooltip::trial};
    ++windows;
    rect[0]=-7;rect[1]=33;rect[2]=rect[0]+t.Width();rect[3]=rect[1]+t.Height();
    return 1;
}
static std::string Local(const char* table,const char* key) {
    Check(!std::strcmp(table,"tooltips"));
    return key;
}
static void Case(Trial t) {
    hudtooltip::Original obj(t.Base());
    obj.OpenTip();
    windows=0;
    Check(Call(0xbdfa80)==layer);
    auto& anchor=obj.anchor;
    std::memcpy(anchor.data+2,t.Anchor().data(),28);
    Word(anchor.Address()+0x54)=7;
    anchor.Flag(0x9d)=1;
    Word(0x151e044)=Bits(t.Offset());
    Word(0x151e048)=Bits(t.Edge());
    U event[15]{};
    Byte(0x18f3b54)=1;
    Byte(P(hudtooltip::world)+0x560)=t.Hidden();
    if (t.Pending()) Check(frontend32::Dispatch(0xbe0950,anchor,event,t.Name().c_str()));
    Byte(0x18f3b54)=t.Enabled();
    Call(0xbe0dd0,{},{layer});
    auto& text=*reinterpret_cast<stats32::Text*>(obj.items[hudtooltip::Text].Address()+0x7c);
    State(Word(0x18f3b30)!=0,Word(0x18f3b50),windows,text.c_str());
    if (t.Pending() && t.Enabled()) obj.Dump();
    obj.Update(.375f);
    Check(frontend32::Dispatch(0xbe0a30,anchor,event,"dismiss tooltip now"));
    Check(!Word(0x18f3b30) && Word(0x18f3b50)==Bits(-1.f));
    obj.StateOf();
    obj.Shutdown();
    Call(0x10bfcf0);
}
} // namespace hudtipplace

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    script32::State vm;
    hudtooltip::Prepare(vm);
    frontend32::localize=hudtipplace::Local;
    unsigned methods[96]{},window=P(methods);
    methods[0x174/4]=P(reinterpret_cast<void*>(hudtipplace::Handle));
    frontend32::Word(0x18ca4d8)=P(&window);
    frontend32::Word(0x10c58ac)=P(reinterpret_cast<void*>(hudtipplace::Window));
    return hudtipplace::Cases(argc,argv,hudtipplace::Case);
}
