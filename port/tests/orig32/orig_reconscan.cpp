#include "recon_events.h"
#include "console.h"
#include "../recon_scan.h"

namespace scans {
using bvser32::Word;
static U flushForm;
static void __cdecl Debug(const char* format,...) {
    if (std::strncmp(format,"BlipMap:",8)) return;
    va_list args;
    va_start(args,format);
    std::printf(" [");
    std::vprintf(format,args);
    std::printf("]");
    va_end(args);
}
struct OriginalScan : Events {
    U donor=0,id=0;
    unit32::Unit extra[7];
    U none[12]{},linksToSource[7]{},size=0;
    explicit OriginalScan(Case c) : Events(c) {
        Call(Word(Word(flushForm)),{0,flushForm},{P(vm.wrapper)});
        Step s{c.i,0};
        spawn32::SetText(a+12,"ARMY_1");
        spawn32::SetText(a+0x28,"observer");
        if (s.Omit()) {
            U result[3]{};
            Call(0x404650,{0,0,0,0,0,P(result)},{r+0x88});
        }
        if (s.Own()) Word(u+0x1b0)=a;
        Word(armies[1]+0x268)=sim;Word(armies[1]+0x270)=P(recon[1]);
        Check(Call(0x67cb40,{},{P(recon[1]),armies[1],0})==P(recon[1]));
        Word(armies[1]+0x108)=P(&donor);Word(armies[1]+0x10c)=P(&donor)+4;
        Word(bp+0x784)=Bits(-.25f);Word(bp+0x78c)=Bits(2.5f);
        id=Allocate(0x100000);
        Word(u+0x198)=id;
        Call(0x76cdf0,{0,db},{id,u+8});
        size=s.Extra();
        for (U j=0;j<size;++j) {
            U p=extra[j].Obj();
            Call(0x4fb060,{},{p+8});
            Word(p+8)=0x1375a6c;
            Check(!vm.Run("other={}"));
            scripttask32::Attach(vm,p+8,"other");
            Word(p+0x1b0)=armies[1];Word(p+0x1ac)=sim;
            Word(p+0x19c)=bp;Word(p+0x23c)=P(none);
            Word(p+0x758)=(j&1) ? p:0;Word(p+0x154)=1;
            for (U addr:{p+0xa0,p+0x1b4}) {
                Word(addr)=Bits(1);Word(addr+16)=Bits(float(2+3*j));Word(addr+24)=Bits(9);
            }
            Word(p+0xd8)=Word(p+0x1d4)=Bits(1);
            Word(p+0x990)=Word(p+0x994)=Word(p+0x99c)=P(linksToSource+j);
            Word(p+0x998)=P(linksToSource+j+1);
            spawn32::SetText(p+0x370,"");
            Word(p+0x198)=Allocate(0x100000);
            Call(0x76cdf0,{0,db},{Word(p+0x198),p+8});
        }
        Word(0x1527610)=s.Debug() ? 0:~0u;
    }
    void Advance(Step s) {
        if (s.Allied()) donor=1;
        Byte(u+0x1a9)=s.Destroyed();
        for (U j=0;j<size;++j) Byte(extra[j].Obj()+0x1a9)=s.phase>=4+(j*3)%4;
        Byte(P(intel)+0x24)=s.Jammer();Byte(P(intel)+0x25)=s.Enabled();
        Byte(bp+0x718)=static_cast<unsigned char>(s.Count());
        for (U j=0;j<8;++j) {
            U g=Word(r+0x40+8*j);
            if (!g) continue;
            U data=Word(g+4);
            for (U k=0;k<Word(g+8)*Word(g+12);++k) Byte(data+k)=s.Cell(j,k);
            if (!s.phase) Call(0x53b810,{u+0xb0},{g,4,Bits(.45f)});
        }
        Call(0x67d9d0,{0,r},{s.elapsed});
    }
    void ClearAll() {
        constexpr U cmd=0x18d7c14;
        Check(!Byte(cmd+8) && Word(cmd+12)==0x6809f0);
        std::swap(armies[0],armies[1]);
        Call(0x861f20,{0,cmd},{sim,0,0,0,0});
        std::swap(armies[0],armies[1]);
    }
    void Erase(bool partial) {
        U context=Word(vm.Get())+0x22c;
        U old=Word(context),first=Word(sim+0x938),last=Word(sim+0x93c);
        Word(context)=sim;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=P(armies+2);
        Check(Word(Word(r)+0x54)==0x67d240);
        Check(!vm.Run(Flush(partial)));
        Word(context)=old;
        Word(sim+0x938)=first;Word(sim+0x93c)=last;
    }
    void ShowList() {
        U first=Word(r+20),last=Word(r+24);
        Print(Word(r+12));Print((Word(r+40)-Word(r+36))/4);Print((last-first)/4);
        Print(influence.raw[7]);Print(Word(proxy+28));
        U grid=Word(r+0x50);
        Print((Word(grid+24)-Word(grid+20))/20);
        for (U it=first;it!=last;it+=4) {
            U b=Word(it),info=Word(b+0x75c);
            U i=0;
            while (i<count && created[i]!=b) ++i;
            if (i==count) { Check(count<32); created[count++]=b; }
            Print(Word(b+0x190));Print(Word(info+4));Print(Byte(info));
            Print(Byte(info+48));Print(Byte(b+0x2f0));Print(Byte(b+0x372));Print(Byte(b+0x37a));
        }
    }
    ~OriginalScan() {
        for (U j=0;j<size;++j) Call(0x76cf70,{db},{Word(extra[j].Obj()+0x198)});
        Call(0x76cf70,{db},{id});
        Call(0x67f330,{0,P(recon[1])},{0});
        FinishEvents();
        for (U j=0;j<size;++j) Call(0x4fb400,{},{extra[j].Obj()+8});
    }
};
} // namespace scans

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
    Call(0x420030);
    Call(0x106f130);
    Call(0x106f480);
    auto* command=console32::FindCommand("recon_debug");
    if (!command || command->value!=0x1527610 || bvser32::Word(command->value)!=~0u) return 3;
    std::printf("%s %s\n",command->name,command->help);
    reconevents::Prepare();
    Call(0x1080310);
    scans::flushForm=bvser32::Word(0x152933c);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(scans::Debug));
    int rc=scans::Run<scans::OriginalScan>(argc>1?std::atoi(argv[1]):256);
    weaponvm::Finish();
    Call(0x10a6b20);
    Call(0x10a6790);
    if (console32::FindCommand("recon_debug")) return 4;
    Call(0x4200f0);
    return rc;
}
