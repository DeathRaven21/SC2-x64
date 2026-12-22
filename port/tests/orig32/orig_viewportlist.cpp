#include "maui_frame.h"
#include "../viewportlist_fixture.h"

namespace mauitest {
static U view[0xce8/4],controls[viewCount][0x180/4],services[41],vtable[4];
static U Control(unsigned i) { return P(controls[i])+0x28; }
static U View(unsigned i) { return P(controls[i])+0x158; }
static unsigned Index(U ptr) {
    unsigned index=(ptr-View(0))/sizeof controls[0];
    Check(index<viewCount && ptr==View(index));
    return index;
}
template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
static void __cdecl BeginProfile() {}
static void __stdcall EndProfile(U) {}
static void __thiscall Reset(U) {
    Check(!Word(Word(0x18f952c)+0x24));
    std::printf(" Z");
}
static void __thiscall UpdateView(U self) { std::printf(" U%u",Index(self)); }
static void __thiscall PrepareView(U self) { std::printf(" P%u",Index(self)); }
static void List(U p) {
    U first=Word(p+4),last=Word(p+8);
    Check(last>=first && (last-first)%12==0 && last<=Word(p+12));
    for (;first!=last;first+=12) PrintItem(Index(Word(first)),Word(first+4),Word(first+8));
}
static bool recursive;
static void __stdcall Draw(U owner,U head,U entries,int row,int col) {
    Check(owner==P(view) && Byte(0x18f9528));
    PrintDraw(head,row,col,Byte(0x18ca583),(Word(entries+8)-Word(entries+4))/12);
    List(entries);
    if (recursive) {
        recursive=false;
        Call(0xa00580,{0,P(view)});
        Check(Byte(0x18f9528));
    }
}
static void __cdecl CaptureTiles(int row,int col,U preview,U target,U block) {
    Check(!block && target==123);
    PrintCapture(row,col,preview&255,Byte(0x18ca583),Word(0x18f9530));
}

struct Original : FrameRoot {
    void Begin() {
        Word(0x18ca588)=P(view);
        Byte(0x1937314)=1;
        Word(0x18f9760)=P(services);
        services[40]=Address(Reset);
        vtable[1]=Address(UpdateView);
        vtable[3]=Address(PrepareView);
        HookJump(0x5190e0,reinterpret_cast<void*>(BeginProfile));
        HookJump(0x5191a0,reinterpret_cast<void*>(EndProfile));
        HookJump(0xa01d30,reinterpret_cast<void*>(Draw));
        HookJump(0x9feeb0,reinterpret_cast<void*>(CaptureTiles));
        view[0xc90/4]=123;
        for (unsigned i=0;i<viewCount;++i) Word(View(i))=P(vtable);
        Construct(Control(0),"window");
        Word(Control(0)+0x100)=RootPtr();
    }
    void Hide(bool hide,int head,int priority) {
        Word(RootPtr()+0x148)=head;
        Word(View(0)+0x1c)=priority;
        Call(0xc20360,{0,Control(0)},{U(hide)});
        std::printf(" V%u",Byte(Control(0)+0xea));
    }
    void Add(U id,int head,int priority) {
        Call(0xa04c70,{0,0,0,0,0,U(priority)},{View(id),U(head)});
    }
    void Remove(U id) { Call(0xa04cd0,{0,0,View(id),0,P(view)}); }
    void Report() {
        std::printf(" L%u",(view[0xc7c/4]-view[0xc74/4])/12);
        List(P(view)+0xc70);
    }
    void Configure(U i) {
        view[0x198/4]=1+(i&1);
        Byte(0x18ca56d)=bool(i&2);
        Byte(0x18ca583)=bool(i&4);
        Word(0x15268d4)=int(i%5)-1;
        Word(0x15268d8)=int(i%7)-2;
        recursive=bool(i&8);
    }
    void UpdateTime(int tick,float part,float elapsed) {
        Regs regs{U(tick)};
        regs.xmm0=Bits(part);regs.xmm1=Bits(elapsed);
        Call(0xa04ed0,regs);
    }
    void Show() {
        Call(0xa00580,{0,P(view)});
        Check(!Byte(0x18f9528));
        U time=Word(0x18f9534),rate=Word(0x18f9538),units=Word(0x18f952c);
        Check(time && rate && units);
        Check(Word(time+0x90)==1 && Word(rate+0x90)==1 && Word(units+0x90)==2);
        PrintFrame(Word(0x18c98b4),Word(0x18c98b0),Word(0x18ca55c),Word(0x18ca58c),
                   Word(0x18ca560),Word(0x18ca584),Word(time+0x24),Word(rate+0x24),Word(units+0x24),
                   Byte(0x18ca583),Word(0x18f9530));
        Word(units+0x24)=73;
    }
    void Finish() {
        U p=P(view)+0xc70;
        Call(0xa056b0,{0,0,0,0,p});
        Check(!Word(p+4) && !Word(p+8) && !Word(p+12));
        Delete(Control(0));
        Word(0x18ca588)=0;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareFrame();
    auto r=mauitest::ViewportCases<mauitest::Original>(argc,argv);
    mauitest::FinishFrame();
    return r;
}
