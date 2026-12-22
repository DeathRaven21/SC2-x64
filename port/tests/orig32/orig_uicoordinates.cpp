#include "orig32.h"
#include "../uicoordinates_fixture.h"

namespace uicoordinates {
struct Original {
    static inline Original* current=nullptr;
    U* vtable=entries;
    U entries[8]{};
    Trial* trial=nullptr;
    static U __cdecl Device() { return P(current); }
    static U __thiscall Width(Original* p,U head) { return p->trial->Width(head); }
    static U __thiscall Height(Original* p,U head) { return p->trial->Height(head); }
    Original() {
        current=this;
        entries[6]=P(reinterpret_cast<void*>(Width));
        entries[7]=P(reinterpret_cast<void*>(Height));
        HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    }
    void Test(Trial& t) {
        trial=&t;
        Pair a{},b{},c{};
        Check(Call(0xa4c200,{0,0,0,0,P(&a)},{t.head,P(&t.point)})==P(&a));
        Check(Call(0xa4c270,{0,0,0,0,P(&b)},{t.head,P(&t.point)})==P(&b));
        Check(Call(0xa4c2e0,{0,P(&t.size),P(&t.point)},{P(&c)})==P(&c));
        t.Print(a,b,c);
    }
};
} // namespace uicoordinates
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return uicoordinates::Run<uicoordinates::Original>(argc,argv);
}
