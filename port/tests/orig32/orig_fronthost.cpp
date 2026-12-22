#include "bvser.h"
#include "../fronthost_fixture.h"
#include <windows.h>

namespace fronthost {
using bvser32::Word;
constexpr U self=0x18f6020,slot=self+0x94,link=0x18f2088;
static void __stdcall OnClose(U mode) { ShowClose(mode!=0,Word(link)!=0,Word(slot)!=0); }
static void __cdecl OnReset() { Word(link)=0;std::printf(" r0"); }
struct Original {
    U other=0;
    Original() {
        Check(Call(0xc49e90)==self);
        Word(self+0x7c)=0;
    }
    ~Original() {
        Check(!Word(slot) && !Word(link) && !other);
        Call(0xc49f80,{},{self});
    }
    void Create() {
        U manager=Call(0xad53c0);
        Call(0xc4b150,{manager});
        Check(Word(slot)==manager);
    }
    void Attach() { Check(Call(0xaea750,{},{Word(slot)})&255); }
    void Other() {
        other=Call(0xad53c0);
        Check(Call(0xaea750,{},{other})&255);
    }
    void RemoveOther() {
        Call(bvser32::Slot(other,2),{0,other},{1});
        other=0;
    }
    void Close() { Call(0xc4b160); }
    bool Reset() { return Call(0xc4b180)&255; }
    void Host(bool value) { Call(0xc4c4a0,{},{value}); }
    void Cancel() { Call(0xc4c540); }
    void Listen() { Check(Call(0xad4eb0,{0,Word(slot)},{0,0xc4c4a0})&255); }
    void Notify(bool value,U reason) {
        Check(Call(0xadbb10,{0,Word(slot),0,0,0,P(&reason)},{value})&255);
    }
    void Show() {
        U current=Call(0xc4b130,{0,0,0,0,0,self});
        Check(!current || current==Word(slot));
        std::printf(" %d%d%d.%d",Word(slot)!=0,current!=0,Word(link)!=0,int(Word(self+0x7c)));
    }
};
} // namespace fronthost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xaea910,reinterpret_cast<void*>(fronthost::OnClose));
    HookJump(0xaea9c0,reinterpret_cast<void*>(fronthost::OnReset));
    return fronthost::Run<fronthost::Original>(argc,argv);
}
